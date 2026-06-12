#include "texc/domain/tex_analyzer.hpp"
#include <cctype>
#include <regex>
#include <sstream>

namespace texc::domain {

static std::string without_ext_tex(const std::string& p) {
    if (p.size() > 4 && p.substr(p.size() - 4) == ".tex") return p.substr(0, p.size() - 4);
    return p;
}

bool TexAnalyzer::has_input(const std::string& tex, const std::string& path) {
    const std::string noext = without_ext_tex(path);
    return (tex.find("\\input{" + path + "}") != std::string::npos) ||
           (tex.find("\\include{" + path + "}") != std::string::npos) ||
           (tex.find("\\input{" + noext + "}") != std::string::npos) ||
           (tex.find("\\include{" + noext + "}") != std::string::npos);
}

std::string TexAnalyzer::ensure_input(const std::string& tex, const std::string& input_path) {
    const std::string needle = "\\input{" + input_path + "}";
    if (has_input(tex, input_path)) return tex;
    const std::string end = "\\end{document}";
    auto pos = tex.rfind(end);
    if (pos == std::string::npos) {
        std::string out = tex;
        if (!out.empty() && out.back() != '\n') out.push_back('\n');
        out += needle + "\n";
        return out;
    }
    std::string out = tex.substr(0, pos);
    if (!out.empty() && out.back() != '\n') out.push_back('\n');
    out += needle + "\n";
    out += tex.substr(pos);
    return out;
}

std::string TexAnalyzer::remove_input(const std::string& tex, const std::string& input_path) {
    std::istringstream iss(tex);
    std::string line;
    std::string out;
    const std::string noext = without_ext_tex(input_path);
    const std::string needles[] = {
        "\\input{" + input_path + "}",
        "\\include{" + input_path + "}",
        "\\input{" + noext + "}",
        "\\include{" + noext + "}"
    };
    while (std::getline(iss, line)) {
        bool skip = false;
        for (const auto& n : needles) {
            if (line.find(n) != std::string::npos) { skip = true; break; }
        }
        if (skip) continue;
        out += line;
        out.push_back('\n');
    }
    if (!tex.empty() && tex.back() != '\n' && !out.empty() && out.back() == '\n') out.pop_back();
    return out;
}

std::string TexAnalyzer::rename_input(const std::string& tex, const std::string& old_path, const std::string& new_path) {
    std::string out = tex;
    const std::string old_noext = without_ext_tex(old_path);
    const std::string new_noext = without_ext_tex(new_path);
    const std::pair<std::string, std::string> repls[] = {
        {"\\input{" + old_path + "}", "\\input{" + new_path + "}"},
        {"\\include{" + old_path + "}", "\\include{" + new_path + "}"},
        {"\\input{" + old_noext + "}", "\\input{" + new_noext + "}"},
        {"\\include{" + old_noext + "}", "\\include{" + new_noext + "}"}
    };
    for (const auto& [from, to] : repls) {
        size_t pos = 0;
        while ((pos = out.find(from, pos)) != std::string::npos) {
            out.replace(pos, from.size(), to);
            pos += to.size();
        }
    }
    return out;
}

bool TexAnalyzer::has_package(const std::string& tex, const std::string& package) {
    const bool direct = tex.find("\\usepackage{" + package + "}") != std::string::npos;
    const bool with_opts = (tex.find("\\usepackage[") != std::string::npos) &&
                           (tex.find("]{" + package + "}") != std::string::npos);
    return direct || with_opts;
}

std::string TexAnalyzer::ensure_package(const std::string& tex, const std::string& package) {
    if (has_package(tex, package)) return tex;
    const std::string line = "\\usepackage{" + package + "}";
    auto pos = tex.find("\\begin{document}");
    std::string out;
    if (pos == std::string::npos) {
        out = tex;
        if (!out.empty() && out.back() != '\n') out.push_back('\n');
        out += line + "\n";
        return out;
    }
    out = tex.substr(0, pos);
    if (!out.empty() && out.back() != '\n') out.push_back('\n');
    out += line + "\n";
    out += tex.substr(pos);
    return out;
}

std::string TexAnalyzer::ensure_biblatex(const std::string& tex, const std::string& bibfile) {
    std::string out = tex;
    if (!has_package(out, "biblatex")) {
        auto pos = out.find("\\begin{document}");
        const std::string ins = std::string("\\usepackage[backend=biber]{biblatex}\n") +
                                "\\addbibresource{" + bibfile + "}\n";
        if (pos == std::string::npos) {
            if (!out.empty() && out.back() != '\n') out.push_back('\n');
            out += ins;
        } else {
            std::string prefix = out.substr(0, pos);
            if (!prefix.empty() && prefix.back() != '\n') prefix.push_back('\n');
            out = prefix + ins + out.substr(pos);
        }
    } else {
        const std::string add = "\\addbibresource{" + bibfile + "}";
        if (out.find(add) == std::string::npos) {
            auto pos = out.find("\\begin{document}");
            const std::string line = add + "\n";
            if (pos == std::string::npos) out += line;
            else out.insert(pos, line);
        }
    }
    if (out.find("\\printbibliography") == std::string::npos) {
        auto end = out.rfind("\\end{document}");
        const std::string pb = "\\printbibliography\n";
        if (end == std::string::npos) {
            if (!out.empty() && out.back() != '\n') out.push_back('\n');
            out += pb;
        } else {
            std::string prefix = out.substr(0, end);
            if (!prefix.empty() && prefix.back() != '\n') prefix.push_back('\n');
            out = prefix + pb + out.substr(end);
        }
    }
    return out;
}

std::string TexAnalyzer::extract_document_class(const std::string& tex) {
    std::regex re(R"(\\documentclass(?:\[[^\]]*\])?\{([^}]+)\})");
    std::smatch m;
    if (std::regex_search(tex, m, re)) return m[1].str();
    return "";
}

static std::string strip_comments_copy(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '%') {
            while (i < s.size() && s[i] != '\n') ++i;
            if (i < s.size()) out.push_back('\n');
            continue;
        }
        out.push_back(c);
    }
    return out;
}

std::size_t TexAnalyzer::count_words(const std::string& tex) {
    std::string s = strip_comments_copy(tex);
    std::size_t words = 0;
    bool in_word = false;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c == '\\') {
            ++i;
            while (i < s.size() && std::isalpha(static_cast<unsigned char>(s[i]))) ++i;
            if (i < s.size() && s[i] == '*') ++i;
            while (i < s.size()) {
                while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
                if (i < s.size() && s[i] == '[') {
                    int depth = 0;
                    while (i < s.size()) {
                        if (s[i] == '[') ++depth;
                        else if (s[i] == ']') { --depth; if (depth == 0) { ++i; break; } }
                        ++i;
                    }
                    continue;
                }
                break;
            }
            if (i == 0) continue;
            --i;
            in_word = false;
            continue;
        }
        if (c == '{' || c == '}' || c == '$' || c == '&' || c == '_' || c == '^' || c == '~' || c == '#') {
            in_word = false;
            continue;
        }
        if (std::isalpha(c) || std::isdigit(c) || c >= 0x80) {
            if (!in_word) { ++words; in_word = true; }
        } else {
            in_word = false;
        }
    }
    return words;
}

std::size_t TexAnalyzer::count_todos(const std::string& tex) {
    std::size_t count = 0;
    for (size_t i = 0; i + 3 < tex.size(); ++i) {
        char c0 = static_cast<char>(std::toupper(static_cast<unsigned char>(tex[i])));
        char c1 = static_cast<char>(std::toupper(static_cast<unsigned char>(tex[i + 1])));
        char c2 = static_cast<char>(std::toupper(static_cast<unsigned char>(tex[i + 2])));
        char c3 = static_cast<char>(std::toupper(static_cast<unsigned char>(tex[i + 3])));
        if (c0 == 'T' && c1 == 'O' && c2 == 'D' && c3 == 'O') { ++count; i += 3; continue; }
        if (i + 4 < tex.size()) {
            char c4 = static_cast<char>(std::toupper(static_cast<unsigned char>(tex[i + 4])));
            if (c0 == 'F' && c1 == 'I' && c2 == 'X' && c3 == 'M' && c4 == 'E') { ++count; i += 4; }
        }
    }
    return count;
}

std::size_t TexAnalyzer::count_sections(const std::string& tex) {
    std::size_t count = 0;
    const std::string needle = "\\section{";
    size_t pos = 0;
    while ((pos = tex.find(needle, pos)) != std::string::npos) { ++count; pos += needle.size(); }
    return count;
}

std::size_t TexAnalyzer::count_chapters(const std::string& tex) {
    std::size_t count = 0;
    const std::string needle = "\\chapter{";
    size_t pos = 0;
    while ((pos = tex.find(needle, pos)) != std::string::npos) { ++count; pos += needle.size(); }
    return count;
}

} // namespace texc::domain
