#pragma once

#include <httplib.h>

#include <string>

namespace minicc {

void configureApiServer(httplib::Server& server, std::string allowedOrigin);

} // namespace minicc
