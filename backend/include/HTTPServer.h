#pragma once

#include "Collector.h"
#include <memory>
#include <string>

#include <httplib.h>
#include <nlohmann/json.hpp>

class WebServer {
public:
    WebServer(Collector& collector, int port = 8080);
    ~WebServer();

    void run();
    void stop();

private:
    std::string snapshotToJson(const Metrics::SystemSnapshot& snap);

    Collector& collector_;
    int port_;
    std::unique_ptr<httplib::Server> server_;
    std::atomic<bool> running_{false};
};