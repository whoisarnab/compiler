#pragma once

#include <httplib.h>

#include <string>

namespace minicc::api {

inline constexpr std::size_t kMaximumRequestBytes = 64 * 1024;
inline constexpr std::size_t kMaximumSourceBytes = 60 * 1024;

void registerCompilationRoutes(httplib::Server& server, const std::string& allowedOrigin);

} // namespace minicc::api
