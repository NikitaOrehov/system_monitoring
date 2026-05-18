#include "../include/Collector.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <dirent.h>
#include <fstream>
#include <pwd.h>
#include <sstream>
#include <sys/types.h>
#include <unistd.h>

using namespace Metrics;
using namespace std::chrono;

Collector::~Collector() {
    stop();
}

void Collector::start() {
    if (running_) return;
    running_ = true;
    worker_ = std::make_unique<std::thread>(&Collector::updateLoop, this);
}

void Collector::stop() {
    running_ = false;
    if (worker_ && worker_->joinable()) {
        worker_->join();
    }
}

SystemSnapshot Collector::getSnapshot() const {
    std::shared_lock lock(mutex_);
    return currentSnapshot_;
}

Collector::Loadavg Collector::extractLoadavg() {
    std::ifstream file("/proc/loadavg");
    if (!file.is_open()) return {};
    Loadavg res;
    std::string line;
    if (!std::getline(file, line)) return {};
    std::istringstream ss(line);
    ss >> res.loadavg1 >> res.loadavg5 >> res.loadavg15;
    return res;
}

std::vector<Collector::CPUTime> Collector::extractCPU() {
    std::ifstream file("/proc/stat");
    if (!file.is_open()) return {};
    std::vector<CPUTime> metrics;
    std::string line;
    while (std::getline(file, line)) {
        if (line.rfind("cpu", 0) != 0) break;
        std::istringstream ss(line);
        std::string cpuName;
        ss >> cpuName;
        CPUTime time;
        uint64_t val;
        int fieldIndex = 0;
        while (fieldIndex < 8 && ss >> val) {
            time.total += val;
            if (fieldIndex == 3 || fieldIndex == 4) {
                time.idle += val;
            }
            ++fieldIndex;
        }
        metrics.push_back(time);
    }
    return metrics;
}

Collector::RawMem Collector::extractRawMem() {
    std::ifstream file("/proc/meminfo");
    if (!file.is_open()) return {};
    RawMem raw;
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream ss(line);
        std::string key;
        uint64_t value;
        if (ss >> key >> value) {
            if (key == "MemTotal:")      raw.total = value;
            else if (key == "MemFree:")  raw.free = value;
            else if (key == "MemAvailable:") raw.available = value;
            else if (key == "Buffers:")   raw.buffers = value;
            else if (key == "Cached:")    raw.cached = value;
            else if (key == "SwapTotal:") raw.swap_total = value;
            else if (key == "SwapFree:")  raw.swap_free = value;
        }
    }
    return raw;
}

void Collector::updateCPU() {
    auto current = extractCPU();
    if (current.empty()) return;
    Loadavg avg = extractLoadavg();
    CPU cpu;
    cpu.load_avg_1  = avg.loadavg1;
    cpu.load_avg_5  = avg.loadavg5;
    cpu.load_avg_15 = avg.loadavg15;
    if (!prevCpuStats_.empty() && prevCpuStats_.size() == current.size()) {
        double totalDelta = static_cast<double>(current[0].total - prevCpuStats_[0].total);
        double idleDelta  = static_cast<double>(current[0].idle  - prevCpuStats_[0].idle);
        cpu.total_percent = (totalDelta > 0) ? (1.0 - idleDelta / totalDelta) * 100.0 : 0.0;
        for (size_t i = 1; i < current.size(); ++i) {
            double coreTotal = static_cast<double>(current[i].total - prevCpuStats_[i].total);
            double coreIdle  = static_cast<double>(current[i].idle  - prevCpuStats_[i].idle);
            double percent = (coreTotal > 0) ? (1.0 - coreIdle / coreTotal) * 100.0 : 0.0;
            cpu.per_core_percent.push_back(percent);
        }
    } else {
        cpu.total_percent = 0.0;
        cpu.per_core_percent.resize(current.size() - 1, 0.0);
    }
    prevCpuStats_ = std::move(current);
    std::unique_lock lock(mutex_);
    currentSnapshot_.cpu = cpu;
}

void Collector::updateMemory() {
    RawMem raw = extractRawMem();
    Memory mem{};
    if (raw.total == 0) {
        std::unique_lock lock(mutex_);
        currentSnapshot_.memory = mem;
        return;
    }
    mem.total_kb = raw.total;
    mem.available_kb = raw.available;
    uint64_t usedCalc = raw.total - raw.free - raw.buffers - raw.cached;
    mem.used_kb = (raw.total >= raw.free + raw.buffers + raw.cached) ? usedCalc : 0;
    mem.swap_total_kb = raw.swap_total;
    mem.swap_used_kb = (raw.swap_total >= raw.swap_free) ? raw.swap_total - raw.swap_free : 0;
    std::unique_lock lock(mutex_);
    currentSnapshot_.memory = mem;
}

namespace {
    bool readProcessInfo(int pid, Process& proc, uint64_t& ticks) {
        std::string statPath = "/proc/" + std::to_string(pid) + "/stat";
        std::ifstream statFile(statPath);
        if (!statFile) return false;
        std::string line;
        if (!std::getline(statFile, line)) return false;
        
        proc.pid = pid;
        
        size_t openPos = line.find('(');
        size_t closePos = line.rfind(')');
        if (openPos == std::string::npos || closePos == std::string::npos || openPos >= closePos) {
            return false;
        }
        proc.name = line.substr(openPos + 1, closePos - openPos - 1);
        
        std::string remaining = line.substr(closePos + 1);
        std::istringstream ss(remaining);
        
        char st;
        ss >> st;
        proc.state = st;
        
        std::string dummy;
        for (int i = 0; i < 10; ++i) ss >> dummy;
        
        uint64_t utime, stime;
        ss >> utime >> stime;
        ticks = utime + stime;
        
        std::string statusPath = "/proc/" + std::to_string(pid) + "/status";
        std::ifstream statusFile(statusPath);
        if (!statusFile) return true;
        
        proc.user = "unknown";
        proc.rss_kb = 0;
        std::string statusLine;
        while (std::getline(statusFile, statusLine)) {
            std::istringstream ls(statusLine);
            std::string key;
            ls >> key;
            if (key == "Uid:") {
                uid_t uid;
                ls >> uid;
                struct passwd* pwd = getpwuid(uid);
                if (pwd) proc.user = pwd->pw_name;
                else proc.user = std::to_string(uid);
            } else if (key == "VmRSS:") {
                ls >> proc.rss_kb;
            }
        }
        return true;
    }
}

void Collector::updateProcesses(const std::vector<CPUTime>& oldCpuStats,
                                const std::vector<CPUTime>& newCpuStats) {
    uint64_t totalCpuDelta = 0;
    if (!oldCpuStats.empty() && !newCpuStats.empty()) {
        totalCpuDelta = newCpuStats[0].total - oldCpuStats[0].total;
    }
    long clk_tck = sysconf(_SC_CLK_TCK);
    double totalCpuSeconds = (clk_tck > 0) ? (static_cast<double>(totalCpuDelta) / clk_tck) : 1.0;

    DIR* dir = opendir("/proc");
    if (!dir) {
        std::unique_lock lock(mutex_);
        currentSnapshot_.processes.clear();
        return;
    }
    std::vector<int> pids;
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_type == DT_DIR) {
            char* end;
            long pid = strtol(entry->d_name, &end, 10);
            if (*end == '\0') pids.push_back(pid);
        }
    }
    closedir(dir);

    std::vector<Process> processes;
    processes.reserve(pids.size());
    for (int pid : pids) {
        Process proc{};
        uint64_t currentTicks = 0;
        if (!readProcessInfo(pid, proc, currentTicks))
            continue;
        auto it = prevProcessTicks_.find(pid);
        if (it != prevProcessTicks_.end() && totalCpuDelta > 0) {
            uint64_t delta = currentTicks - it->second;
            proc.cpu_percent = 100.0 * (static_cast<double>(delta) / clk_tck) / totalCpuSeconds;
        } else {
            proc.cpu_percent = 0.0;
        }
        prevProcessTicks_[pid] = currentTicks;
        {
            std::shared_lock lock(mutex_);
            uint64_t totalMem = currentSnapshot_.memory.total_kb;
            if (totalMem > 0)
                proc.mem_percent = 100.0 * proc.rss_kb / totalMem;
            else
                proc.mem_percent = 0.0;
        }
        processes.push_back(proc);
    }

    for (auto it = prevProcessTicks_.begin(); it != prevProcessTicks_.end(); ) {
        if (!std::any_of(pids.begin(), pids.end(), [&](int p) { return p == it->first; }))
            it = prevProcessTicks_.erase(it);
        else
            ++it;
    }

    std::sort(processes.begin(), processes.end(),
              [](const Process& a, const Process& b) {
                  return a.cpu_percent > b.cpu_percent;
              });
    if (processes.size() > 30)
        processes.resize(30);

    std::unique_lock lock(mutex_);
    currentSnapshot_.processes = std::move(processes);
}

void Collector::updateLoop() {
    constexpr auto interval = seconds(1);
    while (running_) {
        auto start = steady_clock::now();
        
        auto oldCpuStats = prevCpuStats_;
        
        updateCPU();
        updateMemory();
        updateProcesses(oldCpuStats, prevCpuStats_);
        
        auto elapsed = steady_clock::now() - start;
        auto sleepTime = interval - duration_cast<microseconds>(elapsed);
        if (sleepTime > microseconds(0))
            std::this_thread::sleep_for(sleepTime);
    }
}