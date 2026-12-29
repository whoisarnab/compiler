#include "minicc/ApiServer.hpp"

#include "minicc/api/ApiErrors.hpp"
#include "minicc/api/ApiSerialization.hpp"
#include "minicc/api/HttpResponse.hpp"
#include "minicc/api/RequestHandler.hpp"

#include <nlohmann/json.hpp>

#include <string>

namespace minicc {

void configureApiServer(httplib::Server& server, std::string allowedOrigin) {
    server.set_payload_max_length(api::kMaximumRequestBytes);
    server.set_read_timeout(5, 0);
    server.set_write_timeout(5, 0);
    server.set_idle_interval(30, 0);

    api::registerCompilationRoutes(server, allowedOrigin);

    auto health = [allowedOrigin](const httplib::Request& request, httplib::Response& response) {
        api::sendJson(request, response,
                      {{"available", true}, {"compiler_version", api::kCompilerVersion},
                       {"api_version", api::kApiVersion}}, 200, allowedOrigin);
    };
    server.Get("/api/v1/health", health);
    server.Get("/api/health", health);

    auto version = [allowedOrigin](const httplib::Request& request, httplib::Response& response) {
        api::sendJson(request, response,
                      {{"compiler_version", api::kCompilerVersion},
                       {"language_version", api::kLanguageVersion},
                       {"api_version", api::kApiVersion}}, 200, allowedOrigin);
    };
    server.Get("/api/v1/version", version);
    server.Get("/api/version", version);

    server.Options(R"(/api(/v1)?/(compile|analyze|health|version))",
                   [allowedOrigin](const httplib::Request& request, httplib::Response& response) {
        response.status = 204;
        api::applyCorsHeaders(request, response, allowedOrigin);
    });

    api::installErrorHandler(server, allowedOrigin);
}

} // namespace minicc
