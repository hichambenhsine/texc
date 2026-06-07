#pragma once
#include <map>
#include <string>
#include <variant>
#include <vector>

namespace texc::domain {

struct TomlValue;
using TomlArray = std::vector<TomlValue>;
using TomlTable = std::map<std::string, TomlValue>;

struct TomlValue {
    using Variant = std::variant<std::string, bool, TomlArray, TomlTable>;
    Variant data = std::string{};

    TomlValue() = default;
    TomlValue(std::string v) : data(std::move(v)) {}
    TomlValue(const char* v) : data(std::string(v)) {}
    TomlValue(bool v) : data(v) {}
    TomlValue(TomlArray v) : data(std::move(v)) {}
    TomlValue(TomlTable v) : data(std::move(v)) {}

    bool is_string() const { return std::holds_alternative<std::string>(data); }
    bool is_bool() const { return std::holds_alternative<bool>(data); }
    bool is_array() const { return std::holds_alternative<TomlArray>(data); }
    bool is_table() const { return std::holds_alternative<TomlTable>(data); }

    const std::string& as_string() const { return std::get<std::string>(data); }
    bool as_bool() const { return std::get<bool>(data); }
    const TomlArray& as_array() const { return std::get<TomlArray>(data); }
    const TomlTable& as_table() const { return std::get<TomlTable>(data); }
    TomlArray& as_array() { return std::get<TomlArray>(data); }
    TomlTable& as_table() { return std::get<TomlTable>(data); }
};

class TomlParser {
public:
    static TomlTable parse(const std::string& text);
    static std::string serialize(const TomlTable& table);
};

} // namespace texc::domain
