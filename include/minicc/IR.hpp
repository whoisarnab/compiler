#pragma once

#include "minicc/Ast.hpp"

#include <string>
#include <vector>

namespace minicc {

struct IRInstruction {
    std::string text;
};

class IRGenerator {
public:
    std::vector<IRInstruction> generate(const Program& program);
};

std::string irToString(const std::vector<IRInstruction>& instructions);

} // namespace minicc
