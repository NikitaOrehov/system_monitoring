#include "HTTPServer.h"
#include <fstream>
#include <sstream>

using namespace Metrics;

static std::string readFile(const std::string& path) {
    std::ifstream t(path);
    if (!t) return "";
    std::ostringstream ss;
    ss << t.rdbuf();
    return ss.str();
}

WebServer::WebServer(Collector& collector, int port)
    : collector_(collector), port_(port) {
    server_ = std::make_unique<httplib::Server>();
}

WebServer::~WebServer() {
    stop();
}

void WebServer::run() {
    server_->Get("/", [](const httplib::Request&, httplib::Response& res) {
        res.set_content(readFile("../frontend/dist/index.html"), "text/html; charset=utf-8");
    });
    server_->Get("/style.css", [](const httplib::Request&, httplib::Response& res) {
        res.set_content(readFile("../frontend/dist/style.css"), "text/css");
    });
    server_->Get("/app.js", [](const httplib::Request&, httplib::Response& res) {
        res.set_content(readFile("../frontend/dist/app.js"), "application/javascript");
    });
    server_->Get("/data", [this](const httplib::Request&, httplib::Response& res) {
        auto snap = collector_.getSnapshot();
        res.set_content(snapshotToJson(snap), "application/json");
    });

    running_ = true;
    server_->listen("0.0.0.0", port_);
}

void WebServer::stop() {
    running_ = false;
    if (server_) server_->stop();
}

std::string WebServer::snapshotToJson(const SystemSnapshot& snap) {
    nlohmann::json j;

    j["cpu"]["total_percent"] = snap.cpu.total_percent;
    j["cpu"]["per_core"] = snap.cpu.per_core_percent;
    j["cpu"]["load_avg"] = {snap.cpu.load_avg_1, snap.cpu.load_avg_5, snap.cpu.load_avg_15};

    j["memory"]["total_kb"] = snap.memory.total_kb;
    j["memory"]["used_kb"] = snap.memory.used_kb;
    j["memory"]["available_kb"] = snap.memory.available_kb;
    j["memory"]["swap_total_kb"] = snap.memory.swap_total_kb;
    j["memory"]["swap_used_kb"] = snap.memory.swap_used_kb;

    nlohmann::json procArr = nlohmann::json::array();
    for (const auto& p : snap.processes) {
        nlohmann::json pj;
        pj["pid"] = p.pid;
        pj["name"] = p.name;
        pj["user"] = p.user;
        pj["state"] = std::string(1, p.state);
        pj["cpu_percent"] = p.cpu_percent;
        pj["mem_percent"] = p.mem_percent;
        pj["rss_kb"] = p.rss_kb;
        procArr.push_back(pj);
    }
    j["processes"] = procArr;

    return j.dump();
}