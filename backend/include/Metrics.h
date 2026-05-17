#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Metrics {

struct CPU {
    double total_percent = 0.0;
    std::vector<double> per_core_percent;
    double load_avg_1 = 0.0;
    double load_avg_5 = 0.0;
    double load_avg_15 = 0.0;
};

struct Memory {
    uint64_t total_kb = 0;
    uint64_t used_kb = 0;
    uint64_t available_kb = 0;
    uint64_t swap_total_kb = 0;
    uint64_t swap_used_kb = 0;
};

struct Process {
    int pid = 0;
    std::string name;
    std::string user;
    char state = '?';
    double cpu_percent = 0.0;
    double mem_percent = 0.0;
    uint64_t rss_kb = 0;
};

struct SystemSnapshot {
    CPU cpu;
    Memory memory;
    std::vector<Process> processes;
};

} 