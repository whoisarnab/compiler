#pragma once

#include "minicc/Common.hpp"
#include "minicc/Lexer.hpp"

#include <optional>
#include <string>
#include <vector>

namespace minicc {

struct CompilationResult {
    bool success{false};
    std::vector<Token> tokens;
    std::optional<std::string> ast;
    std::string semanticStatus{"not_run"};
    std::optional<std::string> ir;
    std::optional<std::string> generatedC;
    std::vector<Diagnostic> diagnostics;
};

CompilationResult compileSource(const std::string& source, const std::string& fileName);

} // namespace minicc
