#pragma once
#include "texc/ports/file_system.hpp"
#include <string>

namespace texc::app {

struct ComponentResult {
    bool ok = false;
    std::string message;
};

class AddComponentService {
public:
    explicit AddComponentService(texc::ports::IFileSystem& fs);

    ComponentResult add_section(const std::string& project_dir, const std::string& name, const std::string& main_tex = "main.tex");
    ComponentResult add_chapter(const std::string& project_dir, const std::string& name, const std::string& main_tex = "main.tex");
    ComponentResult add_bib(const std::string& project_dir, const std::string& main_tex = "main.tex", const std::string& bib_name = "references.bib");
    ComponentResult add_package(const std::string& project_dir, const std::string& package, const std::string& main_tex = "main.tex");
    ComponentResult add_figure(const std::string& project_dir, const std::string& image_path, const std::string& assets_dir = "assets");

private:
    texc::ports::IFileSystem& fs_;
};

} // namespace texc::app
