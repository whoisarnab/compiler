#include "minicc/ApiServer.hpp"

#include <nlohmann/json.hpp>

#include <chrono>
#include <future>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {

using Json = nlohmann::json;
int failures = 0;
constexpr char kPortfolioOrigin[] = "https://portfolio.example";

void check(bool condition, const std::string& name) {
    if (condition) std::cout << "[PASS] " << name << '\n';
    else {
        std::cerr << "[FAIL] " << name << '\n';
        ++failures;
    }
}

class RunningServer {
public:
    RunningServer() {
        minicc::configureApiServer(server_, kPortfolioOrigin);
        port_ = server_.bind_to_any_port("127.0.0.1");
        if (port_ == 0) throw std::runtime_error("could not bind test API server");
        worker_ = std::thread([this] { server_.listen_after_bind(); });

        httplib::Client client("127.0.0.1", port_);
        client.set_connection_timeout(1, 0);
        for (int attempt = 0; attempt < 100; ++attempt) {
            if (client.Get("/api/v1/health")) return;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        server_.stop();
        worker_.join();
        throw std::runtime_error("test API server did not become ready");
    }

    ~RunningServer() {
        server_.stop();
        if (worker_.joinable()) worker_.join();
    }

    int port() const { return port_; }

private:
    httplib::Server server_;
    int port_{0};
    std::thread worker_;
};

httplib::Result postJson(int port, const std::string& path, const std::string& body,
                         const httplib::Headers& headers = {}) {
    httplib::Client client("127.0.0.1", port);
    client.set_connection_timeout(2, 0);
    return client.Post(path, headers, body, "application/json");
}

} // namespace

int main() {
    try {
        RunningServer running;
        httplib::Client client("127.0.0.1", running.port());

        auto health = client.Get("/api/v1/health");
        check(health && health->status == 200 &&
              Json::parse(health->body).value("available", false),
              "Health endpoint reports the API available");

        auto version = client.Get("/api/version");
        check(version && version->status == 200 &&
              Json::parse(version->body).value("compiler_version", "") == "1.0.0" &&
              Json::parse(version->body).contains("language_version"),
              "Version endpoint reports compiler and language versions");

        const std::string validBody =
            R"({"source":"let total: int = 2 + 3; print(total);"})";
        httplib::Headers corsHeaders{{"Origin", kPortfolioOrigin}};
        auto valid = postJson(running.port(), "/api/v1/compile", validBody, corsHeaders);
        bool validResponse = false;
        if (valid && valid->status == 200) {
            Json body = Json::parse(valid->body);
            validResponse = body.value("success", false) &&
                body["tokens"].is_array() && !body["tokens"].empty() &&
                body["ast"].is_string() && body["semantic"].value("status", "") == "passed" &&
                body["ir"].is_string() && body["generated_c"].is_string() &&
                body["generated_c"].get<std::string>().find("long long total = (2 + 3)") != std::string::npos &&
                !body.contains("execution_output") &&
                valid->get_header_value("Access-Control-Allow-Origin") == kPortfolioOrigin;
        }
        check(validResponse, "Valid request returns actual MiniCC compiler stages and CORS headers");

        auto invalid = postJson(running.port(), "/api/analyze",
                                R"({"source":"let n: int = true;"})");
        bool invalidResponse = false;
        if (invalid && invalid->status == 200) {
            Json body = Json::parse(invalid->body);
            invalidResponse = !body.value("success", true) &&
                body["semantic"].value("status", "") == "failed" &&
                !body["diagnostics"].empty() && body["generated_c"].is_null();
        }
        check(invalidResponse, "Invalid MiniLang returns semantic diagnostics without generated C");

        auto syntaxError = postJson(running.port(), "/api/v1/compile",
                                    R"({"source":"let"})");
        bool syntaxResponse = false;
        if (syntaxError && syntaxError->status == 200) {
            Json body = Json::parse(syntaxError->body);
            syntaxResponse = !body.value("success", true) && body["ast"].is_null() &&
                body["semantic"].value("status", "") == "not_run" &&
                !body["diagnostics"].empty();
        }
        check(syntaxResponse, "Malformed MiniLang syntax returns a safe parser diagnostic");

        auto malformed = postJson(running.port(), "/api/v1/compile", "{not json");
        check(malformed && malformed->status == 400 &&
              Json::parse(malformed->body)["error"].value("code", "") == "malformed_json",
              "Malformed JSON returns a structured 400 response");

        auto empty = postJson(running.port(), "/api/v1/compile", R"({"source":""})");
        check(empty && empty->status == 400 &&
              Json::parse(empty->body)["error"].value("code", "") == "empty_source",
              "Empty source is rejected");

        std::string oversized = R"({"source":")" + std::string(70 * 1024, 'x') + R"("})";
        auto tooLarge = postJson(running.port(), "/api/v1/compile", oversized);
        check(tooLarge && tooLarge->status == 413 &&
              Json::parse(tooLarge->body)["error"].value("code", "") == "request_too_large",
              "Oversized request is rejected with 413");

        auto preflight = client.Options("/api/v1/compile",
            httplib::Headers{{"Origin", kPortfolioOrigin},
                             {"Access-Control-Request-Method", "POST"}});
        check(preflight && preflight->status == 204 &&
              preflight->get_header_value("Access-Control-Allow-Methods").find("POST") != std::string::npos,
              "CORS preflight permits configured portfolio requests");

        auto deniedCors = postJson(running.port(), "/api/v1/compile", validBody,
                                   httplib::Headers{{"Origin", "https://other.example"}});
        check(deniedCors && deniedCors->get_header_value("Access-Control-Allow-Origin").empty(),
              "Unconfigured origins receive no CORS allow-origin header");

        std::vector<std::future<bool>> requests;
        for (int i = 0; i < 8; ++i) {
            requests.push_back(std::async(std::launch::async, [port = running.port(), i] {
                const std::string source = "let value: int = " + std::to_string(i) + "; print(value);";
                auto response = postJson(port, "/api/v1/compile",
                    Json{{"source", source}}.dump());
                return response && response->status == 200 &&
                       Json::parse(response->body).value("success", false);
            }));
        }
        bool concurrentRequests = true;
        for (auto& request : requests) concurrentRequests = request.get() && concurrentRequests;
        check(concurrentRequests, "Independent concurrent requests compile successfully");

        auto exec = postJson(running.port(), "/api/v1/compile",
                             R"({"source":"print(1);","execute":true})");
        check(exec && exec->status == 501 &&
              Json::parse(exec->body)["error"].value("code", "") == "execution_unsupported",
              "Execution requests are explicitly rejected");

        auto legacy = client.Get("/api/health");
        check(legacy && legacy->status == 200, "Unversioned compatibility route remains available");
    } catch (const std::exception& error) {
        std::cerr << "API test setup failed: " << error.what() << '\n';
        return 2;
    }

    std::cout << "Failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
