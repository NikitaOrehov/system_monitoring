#pragma once

#include "Metrics.h"
#include <atomic>
#include <map>
#include <memory>
#include <shared_mutex>
#include <mutex>
#include <thread>
#include <vector>

class Collector {
public:
    Collector() = default;
    ~Collector();
    Collector(const Collector&) = delete;
    Collector& operator=(const Collector&) = delete;

    void start();
    void stop();
    Metrics::SystemSnapshot getSnapshot() const;

private:
    struct CPUTime {
        uint64_t total = 0;
        uint64_t idle = 0;
    };

    struct Loadavg {
        double loadavg1 = 0;
        double loadavg5 = 0;
        double loadavg15 = 0;
    };

    struct RawMem {
        uint64_t total = 0;
        uint64_t free = 0;
        uint64_t available = 0;
        uint64_t buffers = 0;
        uint64_t cached = 0;
        uint64_t swap_total = 0;
        uint64_t swap_free = 0;
    };

    static Loadavg extractLoadavg();
    static std::vector<CPUTime> extractCPU();
    static RawMem extractRawMem();

    void updateCPU();
    void updateMemory();
    void updateProcesses(const std::vector<CPUTime>& oldCpuStats,
                         const std::vector<CPUTime>& newCpuStats);
    void updateLoop();

    std::vector<CPUTime> prevCpuStats_;
    std::map<int, uint64_t> prevProcessTicks_;

    Metrics::SystemSnapshot currentSnapshot_;
    mutable std::shared_mutex mutex_;

    std::atomic<bool> running_{false};
    std::unique_ptr<std::thread> worker_;
};