#pragma once

#include <httplib.h>

#include <string>

namespace minicc::api {

void installErrorHandler(httplib::Server& server, const std::string& allowedOrigin);

} // namespace minicc::api
