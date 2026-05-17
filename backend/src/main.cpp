#include "Collector.h"
#include "HTTPServer.h"
#include <csignal>
#include <iostream>
#include <thread>
#include <atomic>

std::atomic<bool> g_running{true};

void signalHandler(int /*signum*/) {
    g_running = false;
}

int main() {
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    try {
        Collector collector;
        collector.start();

        WebServer server(collector, 8080);
        std::cout << "Server running at http://localhost:8080" << std::endl;

        std::thread serverThread([&server]() {
            server.run();
        });

        while (g_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        std::cout << "\nShutting down..." << std::endl;
        server.stop();
        if (serverThread.joinable()) {
            serverThread.join();
        }
        collector.stop();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}