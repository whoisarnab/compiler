#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace minicc {

struct Position {
    std::string file;
    int line{1};
    int column{1};

    std::string toString() const;
};

struct Diagnostic {
    Position position;
    std::string message;
};

class Diagnostics {
public:
    void error(Position position, std::string message);
    bool empty() const { return messages_.empty(); }
    const std::vector<std::string>& messages() const { return messages_; }
    const std::vector<Diagnostic>& entries() const { return entries_; }
    std::string formatted() const;

private:
    std::vector<std::string> messages_;
    std::vector<Diagnostic> entries_;
};

enum class ValueType { Int, Float, Bool, String, Void };
std::string typeName(ValueType type);
std::optional<ValueType> parseType(std::string_view name);

} // namespace minicc
