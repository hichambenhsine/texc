#pragma once
#include "texc/domain/project.hpp"
#include "texc/domain/toml_parser.hpp"
#include "texc/ports/file_system.hpp"
#include <string>

namespace texc::cli {

inline std::string joinp(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/' || a.back() == '\\') return a + "/" + b;
    return a + "/" + b;
}

inline texc::domain::ProjectConfig load_project_config(texc::ports::IFileSystem& fs, const std::string& project_dir, std::string& error) {
    texc::domain::ProjectConfig cfg;
    std::string text;
    const std::string path = joinp(project_dir, "texc.toml");
    if (!fs.read_text(path, text)) {
        error = "Cannot read texc.toml in " + project_dir;
        return cfg;
    }
    try {
        auto t = texc::domain::TomlParser::parse(text);
        if (t.count("name") && t["name"].is_string()) cfg.name = t["name"].as_string();
        if (t.count("compiler") && t["compiler"].is_string()) cfg.compiler = t["compiler"].as_string();
        if (t.count("main") && t["main"].is_string()) cfg.main = t["main"].as_string();
        if (t.count("build_dir") && t["build_dir"].is_string()) cfg.build_dir = t["build_dir"].as_string();
        if (t.count("doc_class") && t["doc_class"].is_string()) cfg.doc_class = texc::domain::document_class_from_string(t["doc_class"].as_string());
    } catch (const std::exception& e) {
        error = std::string("Failed to parse texc.toml: ") + e.what();
    }
    return cfg;
}

inline std::string home_dir() {
#if defined(_WIN32)
    const char* h = std::getenv("USERPROFILE");
    if (h && *h) return std::string(h);
    const char* d = std::getenv("HOMEDRIVE");
    const char* p = std::getenv("HOMEPATH");
    if (d && p) return std::string(d) + std::string(p);
    return "";
#else
    const char* h = std::getenv("HOME");
    return h ? std::string(h) : std::string();
#endif
}

} // namespace texc::cli
