#include "minicc/api/ApiErrors.hpp"

#include "minicc/api/ApiSerialization.hpp"
#include "minicc/api/HttpResponse.hpp"

#include <nlohmann/json.hpp>

namespace minicc::api {

void installErrorHandler(httplib::Server& server, const std::string& allowedOrigin) {
    server.set_error_handler([allowedOrigin](const httplib::Request& request, httplib::Response& response) {
        if (!response.body.empty()) {
            applyCorsHeaders(request, response, allowedOrigin);
            return;
        }
        if (response.status == 413) {
            sendJson(request, response,
                     serializeError("request_too_large", "Request body exceeds the configured size limit."),
                     413, allowedOrigin);
        } else if (response.status == 404) {
            sendJson(request, response, serializeError("not_found", "Endpoint not found."),
                     404, allowedOrigin);
        } else {
            sendJson(request, response,
                     serializeError("http_error", "Request could not be completed."),
                     response.status, allowedOrigin);
        }
    });
}

} // namespace minicc::api
