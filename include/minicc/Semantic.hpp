#pragma once

#include "minicc/Ast.hpp"
#include "minicc/Common.hpp"

#include <unordered_map>
#include <vector>

namespace minicc {

class SemanticAnalyzer {
public:
    bool analyze(const Program& program, Diagnostics& diagnostics);
};

} // namespace minicc
