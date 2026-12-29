#include "minicc/api/HttpResponse.hpp"

#include "minicc/api/ApiSerialization.hpp"

#include <nlohmann/json.hpp>

namespace minicc::api {

void applyCorsHeaders(const httplib::Request& request, httplib::Response& response,
                      const std::string& allowedOrigin) {
    response.set_header("Vary", "Origin");
    if (!allowedOrigin.empty() && request.get_header_value("Origin") == allowedOrigin) {
        response.set_header("Access-Control-Allow-Origin", allowedOrigin);
        response.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        response.set_header("Access-Control-Allow-Headers", "Content-Type");
        response.set_header("Access-Control-Max-Age", "600");
    }
    response.set_header("X-MiniCC-API-Version", std::string(kApiVersion));
}

void sendJson(const httplib::Request& request, httplib::Response& response,
              const nlohmann::json& body, int status, const std::string& allowedOrigin) {
    response.status = status;
    response.set_content(body.dump(), "application/json; charset=utf-8");
    applyCorsHeaders(request, response, allowedOrigin);
}

} // namespace minicc::api
