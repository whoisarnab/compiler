#include "minicc/api/RequestHandler.hpp"

#include "minicc/Compiler.hpp"
#include "minicc/api/ApiSerialization.hpp"
#include "minicc/api/HttpResponse.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <string>

namespace minicc::api {

namespace {

std::string normalizedMediaType(std::string value) {
    const auto semicolon = value.find(';');
    if (semicolon != std::string::npos) value.resize(semicolon);
    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), notSpace));
    value.erase(std::find_if(value.rbegin(), value.rend(), notSpace).base(), value.end());
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

void handleCompilation(const httplib::Request& request, httplib::Response& response,
                       const std::string& allowedOrigin) {
    if (normalizedMediaType(request.get_header_value("Content-Type")) != "application/json") {
        sendJson(request, response,
                 serializeError("unsupported_media_type", "Content-Type must be application/json."),
                 415, allowedOrigin);
        return;
    }

    nlohmann::json input = nlohmann::json::parse(request.body, nullptr, false);
    if (input.is_discarded()) {
        sendJson(request, response, serializeError("malformed_json", "Request body is not valid JSON."),
                 400, allowedOrigin);
        return;
    }
    if (!input.is_object() || !input.contains("source") || !input["source"].is_string()) {
        sendJson(request, response,
                 serializeError("invalid_request", "Request must be a JSON object with a string 'source' field."),
                 400, allowedOrigin);
        return;
    }
    for (auto it = input.begin(); it != input.end(); ++it) {
        if (it.key() != "source" && it.key() != "execute") {
            sendJson(request, response,
                     serializeError("invalid_request", "Request contains an unsupported field."),
                     400, allowedOrigin);
            return;
        }
    }
    if (input.contains("execute") && !input["execute"].is_boolean()) {
        sendJson(request, response,
                 serializeError("invalid_request", "'execute' must be a boolean when provided."),
                 400, allowedOrigin);
        return;
    }
    if (input.value("execute", false)) {
        sendJson(request, response,
                 serializeError("execution_unsupported", "Program execution is disabled by the API."),
                 501, allowedOrigin);
        return;
    }

    const std::string& source = input["source"].get_ref<const std::string&>();
    if (source.empty()) {
        sendJson(request, response, serializeError("empty_source", "Source code must not be empty."),
                 400, allowedOrigin);
        return;
    }
    if (source.size() > kMaximumSourceBytes) {
        sendJson(request, response,
                 serializeError("source_too_large", "Source code exceeds the configured size limit."),
                 413, allowedOrigin);
        return;
    }

    const CompilationResult result = compileSource(source, "input.ml");
    sendJson(request, response, serializeCompilation(result), 200, allowedOrigin);
}

} // namespace

void registerCompilationRoutes(httplib::Server& server, const std::string& allowedOrigin) {
    const auto registerRoute = [&server, &allowedOrigin](const std::string& path) {
        server.Post(path, [allowedOrigin](const httplib::Request& request, httplib::Response& response) {
            handleCompilation(request, response, allowedOrigin);
        });
    };
    registerRoute("/api/v1/compile");
    registerRoute("/api/v1/analyze");
    registerRoute("/api/compile");
    registerRoute("/api/analyze");
}

} // namespace minicc::api
