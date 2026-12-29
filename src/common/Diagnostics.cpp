#include "minicc/Common.hpp"

#include <sstream>

namespace minicc {

std::string Position::toString() const {
    return file + ":" + std::to_string(line) + ":" + std::to_string(column);
}

void Diagnostics::error(Position position, std::string message) {
    messages_.push_back(position.toString() + ": error: " + message);
    entries_.push_back(Diagnostic{std::move(position), std::move(message)});
}

std::string Diagnostics::formatted() const {
    std::ostringstream out;
    for (const auto& message : messages_) out << message << '\n';
    return out.str();
}

std::string typeName(ValueType type) {
    switch (type) {
        case ValueType::Int: return "int";
        case ValueType::Float: return "float";
        case ValueType::Bool: return "bool";
        case ValueType::String: return "string";
        case ValueType::Void: return "void";
    }
    return "unknown";
}

std::optional<ValueType> parseType(std::string_view name) {
    if (name == "int") return ValueType::Int;
    if (name == "float") return ValueType::Float;
    if (name == "bool") return ValueType::Bool;
    if (name == "string") return ValueType::String;
    if (name == "void") return ValueType::Void;
    return std::nullopt;
}

} // namespace minicc
