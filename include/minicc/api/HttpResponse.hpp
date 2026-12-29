#pragma once

#include <httplib.h>
#include <nlohmann/json_fwd.hpp>

#include <string>

namespace minicc::api {

void applyCorsHeaders(const httplib::Request& request, httplib::Response& response,
                      const std::string& allowedOrigin);
void sendJson(const httplib::Request& request, httplib::Response& response,
              const nlohmann::json& body, int status, const std::string& allowedOrigin);

} // namespace minicc::api
