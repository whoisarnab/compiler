#pragma once

#include "minicc/Compiler.hpp"

#include <nlohmann/json_fwd.hpp>

#include <string>
#include <string_view>

namespace minicc::api {

inline constexpr std::string_view kCompilerVersion = "1.0.0";
inline constexpr std::string_view kLanguageVersion = "1.0";
inline constexpr std::string_view kApiVersion = "v1";

nlohmann::json serializeError(std::string code, std::string message);
nlohmann::json serializeCompilation(const CompilationResult& result);

} // namespace minicc::api
