#include "minicc/ApiServer.hpp"

#include <charconv>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

std::string envOr(const char* name, std::string fallback) {
    const char* value = std::getenv(name);
    return value && *value ? value : std::move(fallback);
}

bool parsePort(const std::string& value, int& port) {
    const char* begin = value.data();
    const char* end = begin + value.size();
    auto [ptr, error] = std::from_chars(begin, end, port);
    return error == std::errc{} && ptr == end && port > 0 && port <= 65535;
}

} // namespace

int main() {
    const std::string host = envOr("MINICC_HOST", "127.0.0.1");
    const std::string portValue = envOr("MINICC_PORT", "8080");
    const std::string allowedOrigin = envOr("MINICC_CORS_ORIGIN", "");
    int port = 0;
    if (!parsePort(portValue, port)) {
        std::cerr << "MINICC_PORT must be an integer between 1 and 65535.\n";
        return 2;
    }

    httplib::Server server;
    server.new_task_queue = [] { return new httplib::ThreadPool(4); };
    minicc::configureApiServer(server, allowedOrigin);
    if (!server.bind_to_port(host, port)) {
        std::cerr << "Could not bind the API listener.\n";
        return 1;
    }
    std::cout << "MiniCC API listening on " << host << ":" << port << '\n';
    if (!server.listen_after_bind()) {
        std::cerr << "MiniCC API listener stopped unexpectedly.\n";
        return 1;
    }
    return 0;
}
