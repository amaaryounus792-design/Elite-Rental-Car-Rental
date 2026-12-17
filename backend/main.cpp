#include <iostream>
#include <cstdlib>
#include <string>
#include "server.h"

int main(int argc, char** argv) {
    int port = 8080;
    if (const char* env = std::getenv("PORT")) {
        try { port = std::stoi(env); } catch (...) {}
    }
    if (argc > 1) {
        try { port = std::stoi(argv[1]); } catch (...) {}
    }

    // Directory layout is relative to the project root
    std::string frontendDir = "frontend";
    std::string dataDir = "data";

    try {
        elite::startServer(port, frontendDir, dataDir);
    } catch (std::exception& e) {
        std::cerr << "[fatal] " << e.what() << "\n";
        return 1;
    }
    return 0;
}