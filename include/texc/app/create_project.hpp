#pragma once
#include "texc/domain/project.hpp"
#include "texc/ports/console.hpp"
#include "texc/ports/file_system.hpp"
#include "texc/ports/template_source.hpp"
#include <string>
#include <vector>

namespace texc::app {

struct CreateProjectRequest {
    std::string name;
    std::string root_dir; // directory where project folder is created (usually cwd)
    std::string author;
    std::string template_name; // empty => derive from doc_class
    texc::domain::DocumentClass doc_class = texc::domain::DocumentClass::Article;
    std::string compiler = "pdflatex";
    std::vector<std::string> sections;
    std::vector<std::string> chapters;
    bool interactive = false;
    std::string date = "2026-01-01";
};

struct CreateProjectResult {
    bool ok = false;
    std::string message;
    std::string project_dir;
};

class CreateProjectService {
public:
    CreateProjectService(texc::ports::IFileSystem& fs,
                         texc::ports::ITemplateSource& templates,
                         texc::ports::IConsole& console);

    CreateProjectResult create(const CreateProjectRequest& req);

private:
    texc::ports::IFileSystem& fs_;
    texc::ports::ITemplateSource& templates_;
    texc::ports::IConsole& console_;
};

std::string make_texc_toml(const texc::domain::ProjectConfig& cfg);

} // namespace texc::app
