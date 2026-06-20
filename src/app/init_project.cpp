#include "texc/app/init_project.hpp"
#include "texc/app/create_project.hpp"
#include "texc/domain/project.hpp"
#include "texc/domain/tex_analyzer.hpp"
#include "texc/domain/toml_parser.hpp"

namespace texc::app {

static std::string joinp(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/' || a.back() == '\\') return a + b;
    return a + "/" + b;
}

InitProjectService::InitProjectService(texc::ports::IFileSystem& fs) : fs_(fs) {}

InitProjectResult InitProjectService::init(const InitProjectRequest& req) {
    if (req.project_dir.empty()) return {false, "Project directory is required", ""};
    if (!fs_.exists(req.project_dir) || !fs_.is_directory(req.project_dir)) {
        return {false, "Directory does not exist: " + req.project_dir, ""};
    }

    const std::string toml_path = joinp(req.project_dir, "texc.toml");
    if (fs_.exists(toml_path)) {
        return {false, "texc.toml already exists", ""};
    }

    std::string main = "main.tex";
    if (fs_.exists(joinp(req.project_dir, "main.tex"))) {
        main = "main.tex";
    } else {
        // auto-detect a .tex file
        auto nodes = fs_.list_directory(req.project_dir);
        std::string candidate;
        for (const auto& n : nodes) {
            if (n.is_directory) continue;
            if (n.name.size() > 4 && n.name.substr(n.name.size() - 4) == ".tex") {
                if (candidate.empty() || n.name < candidate) candidate = n.name;
            }
        }
        if (!candidate.empty()) main = candidate;
    }

    texc::domain::ProjectConfig cfg;
    cfg.name = req.project_dir;
    // use basename-ish
    auto pos = cfg.name.find_last_of("/\\");
    if (pos != std::string::npos && pos + 1 < cfg.name.size()) cfg.name = cfg.name.substr(pos + 1);
    cfg.compiler = req.compiler;
    cfg.main = main;
    cfg.build_dir = "build";
    cfg.doc_class = texc::domain::DocumentClass::Article;

    // try to detect doc class from main
    std::string main_content;
    if (fs_.read_text(joinp(req.project_dir, main), main_content)) {
        auto cls = texc::domain::TexAnalyzer::extract_document_class(main_content);
        if (!cls.empty()) {
            auto dc = texc::domain::document_class_from_string(cls);
            if (dc != texc::domain::DocumentClass::Unknown) cfg.doc_class = dc;
        }
    }

    fs_.create_directories(joinp(req.project_dir, "build"));
    if (!fs_.write_text(toml_path, make_texc_toml(cfg))) {
        return {false, "Failed to write texc.toml", ""};
    }
    return {true, "Initialized texc.toml", main};
}

} // namespace texc::app
