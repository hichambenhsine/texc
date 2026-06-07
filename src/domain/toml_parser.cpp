#include "texc/domain/toml_parser.hpp"
#include <cctype>
#include <sstream>
#include <stdexcept>

namespace texc::domain {
namespace {

struct Parser {
    const std::string& s;
    size_t i = 0;
    TomlTable root;
    TomlTable* current = &root;

    explicit Parser(const std::string& text) : s(text) {}

    char peek() const { return i < s.size() ? s[i] : '\0'; }
    char get() { return i < s.size() ? s[i++] : '\0'; }
    bool eof() const { return i >= s.size(); }

    void skip_ws() {
        while (!eof()) {
            char c = peek();
            if (c == ' ' || c == '\t' || c == '\r') { ++i; continue; }
            if (c == '#') { while (!eof() && peek() != '\n') ++i; continue; }
            break;
        }
    }

    void skip_ws_and_newlines() {
        while (!eof()) {
            char c = peek();
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { ++i; continue; }
            if (c == '#') { while (!eof() && peek() != '\n') ++i; continue; }
            break;
        }
    }

    std::string parse_string() {
        if (get() != '"') throw std::runtime_error("TOML: expected '\"'");
        std::string out;
        while (!eof()) {
            char c = get();
            if (c == '"') return out;
            if (c == '\\') {
                if (eof()) throw std::runtime_error("TOML: unterminated escape");
                char e = get();
                switch (e) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case 'n': out.push_back('\n'); break;
                    case 't': out.push_back('\t'); break;
                    case 'r': out.push_back('\r'); break;
                    default: out.push_back(e); break;
                }
            } else {
                out.push_back(c);
            }
        }
        throw std::runtime_error("TOML: unterminated string");
    }

    std::string parse_bare_key() {
        size_t start = i;
        while (!eof()) {
            char c = peek();
            if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == '.') { ++i; }
            else break;
        }
        if (i == start) throw std::runtime_error("TOML: expected key");
        return s.substr(start, i - start);
    }

    std::string parse_key() {
        skip_ws();
        if (peek() == '"') return parse_string();
        return parse_bare_key();
    }

    TomlValue parse_value() {
        skip_ws();
        char c = peek();
        if (c == '"') return TomlValue(parse_string());
        if (c == '[') return TomlValue(parse_array());
        if (c == 't' || c == 'f') return TomlValue(parse_bool());
        throw std::runtime_error(std::string("TOML: unexpected value starting with '") + c + "'");
    }

    bool parse_bool() {
        if (s.compare(i, 4, "true") == 0) { i += 4; return true; }
        if (s.compare(i, 5, "false") == 0) { i += 5; return false; }
        throw std::runtime_error("TOML: expected boolean");
    }

    TomlArray parse_array() {
        if (get() != '[') throw std::runtime_error("TOML: expected '['");
        TomlArray arr;
        skip_ws_and_newlines();
        if (peek() == ']') { ++i; return arr; }
        while (!eof()) {
            skip_ws_and_newlines();
            arr.push_back(parse_value());
            skip_ws_and_newlines();
            char c = peek();
            if (c == ',') { ++i; skip_ws_and_newlines(); if (peek() == ']') { ++i; return arr; } continue; }
            if (c == ']') { ++i; return arr; }
            throw std::runtime_error("TOML: expected ',' or ']' in array");
        }
        throw std::runtime_error("TOML: unterminated array");
    }

    TomlTable* ensure_table(const std::string& name) {
        // Support dotted table names by walking/creating nested tables.
        TomlTable* table = &root;
        size_t start = 0;
        while (start <= name.size()) {
            size_t dot = name.find('.', start);
            std::string part = (dot == std::string::npos) ? name.substr(start) : name.substr(start, dot - start);
            auto it = table->find(part);
            if (it == table->end()) {
                (*table)[part] = TomlValue(TomlTable{});
                it = table->find(part);
            }
            if (!it->second.is_table()) throw std::runtime_error("TOML: table name conflicts with value: " + name);
            table = &it->second.as_table();
            if (dot == std::string::npos) break;
            start = dot + 1;
        }
        return table;
    }

    void parse_table_header() {
        if (get() != '[') throw std::runtime_error("TOML: expected '['");
        std::string name = parse_key();
        skip_ws();
        if (get() != ']') throw std::runtime_error("TOML: expected ']'");
        current = ensure_table(name);
    }

    void parse_key_value() {
        std::string key = parse_key();
        skip_ws();
        if (get() != '=') throw std::runtime_error("TOML: expected '=' after key '" + key + "'");
        TomlValue val = parse_value();
        (*current)[key] = std::move(val);
    }

    void parse_line() {
        skip_ws();
        if (eof()) return;
        char c = peek();
        if (c == '\n') { ++i; return; }
        if (c == '#') { while (!eof() && peek() != '\n') ++i; return; }
        if (c == '[') { parse_table_header(); skip_ws(); if (peek() == '#') { while (!eof() && peek() != '\n') ++i; } return; }
        parse_key_value();
        skip_ws();
        if (!eof() && peek() == '#') { while (!eof() && peek() != '\n') ++i; }
    }

    TomlTable parse() {
        while (!eof()) {
            parse_line();
            if (!eof() && peek() == '\n') ++i;
        }
        return std::move(root);
    }
};

std::string escape_string(const std::string& in) {
    std::string out;
    out.reserve(in.size() + 8);
    for (char c : in) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"': out += "\\\""; break;
            case '\n': out += "\\n"; break;
            case '\t': out += "\\t"; break;
            case '\r': out += "\\r"; break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

void serialize_value(const TomlValue& v, std::ostringstream& os) {
    if (v.is_string()) {
        os << '"' << escape_string(v.as_string()) << '"';
    } else if (v.is_bool()) {
        os << (v.as_bool() ? "true" : "false");
    } else if (v.is_array()) {
        os << "[";
        const auto& arr = v.as_array();
        for (size_t idx = 0; idx < arr.size(); ++idx) {
            if (idx) os << ", ";
            serialize_value(arr[idx], os);
        }
        os << "]";
    } else if (v.is_table()) {
        os << "{}";
    }
}

} // namespace

TomlTable TomlParser::parse(const std::string& text) {
    Parser p(text);
    return p.parse();
}

std::string TomlParser::serialize(const TomlTable& table) {
    std::ostringstream os;
    for (const auto& [k, v] : table) {
        if (v.is_table()) continue;
        os << k << " = ";
        serialize_value(v, os);
        os << "\n";
    }
    for (const auto& [k, v] : table) {
        if (!v.is_table()) continue;
        os << "\n[" << k << "]\n";
        for (const auto& [tk, tv] : v.as_table()) {
            if (tv.is_table()) continue;
            os << tk << " = ";
            serialize_value(tv, os);
            os << "\n";
        }
    }
    return os.str();
}

} // namespace texc::domain
