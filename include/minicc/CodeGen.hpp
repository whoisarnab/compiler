#pragma once

#include "minicc/Ast.hpp"

#include <string>

namespace minicc {

class CCodeGenerator {
public:
    std::string generate(const Program& program);
};

} // namespace minicc
