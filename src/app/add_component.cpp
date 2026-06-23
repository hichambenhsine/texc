#include "texc/app/add_component.hpp"
#include "texc/domain/tex_analyzer.hpp"

namespace texc::app {

static std::string joinp(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/' || a.back() == '\\') return a + "/" + b;
    return a + "/" + b;
}

static std::string basename_of(const std::string& p) {
    auto pos = p.find_last_of("/\\");
    if (pos == std::string::npos) return p;
    return p.substr(pos + 1);
}

AddComponentService::AddComponentService(texc::ports::IFileSystem& fs) : fs_(fs) {}

ComponentResult AddComponentService::add_section(const std::string& project_dir, const std::string& name, const std::string& main_tex) {
    if (name.empty()) return {false, "Section name is required"};
    const std::string sections_dir = joinp(project_dir, "sections");
    if (!fs_.exists(sections_dir)) fs_.create_directories(sections_dir);
    const std::string rel = "sections/" + name + ".tex";
    const std::string file = joinp(project_dir, rel);
    if (!fs_.exists(file)) {
        if (!fs_.write_text(file, "\\section{" + name + "}\n\n")) return {false, "Failed to write section file"};
    }
    const std::string main_path = joinp(project_dir, main_tex);
    std::string content;
    if (!fs_.read_text(main_path, content)) return {false, "Cannot read " + main_tex};
    auto updated = texc::domain::TexAnalyzer::ensure_input(content, rel);
    if (updated != content) {
        if (!fs_.write_text(main_path, updated)) return {false, "Failed to update " + main_tex};
    }
    return {true, "Added section " + name};
}

ComponentResult AddComponentService::add_chapter(const std::string& project_dir, const std::string& name, const std::string& main_tex) {
    if (name.empty()) return {false, "Chapter name is required"};
    const std::string chapters_dir = joinp(project_dir, "chapters");
    if (!fs_.exists(chapters_dir)) fs_.create_directories(chapters_dir);
    const std::string rel = "chapters/" + name + ".tex";
    const std::string file = joinp(project_dir, rel);
    if (!fs_.exists(file)) {
        if (!fs_.write_text(file, "\\chapter{" + name + "}\n\n")) return {false, "Failed to write chapter file"};
    }
    const std::string main_path = joinp(project_dir, main_tex);
    std::string content;
    if (!fs_.read_text(main_path, content)) return {false, "Cannot read " + main_tex};
    const std::string includeLine = "\\include{chapters/" + name + "}";
    if (content.find(includeLine) == std::string::npos) {
        auto pos = content.rfind("\\end{document}");
        if (pos == std::string::npos) content += includeLine + "\n";
        else {
            std::string prefix = content.substr(0, pos);
            if (!prefix.empty() && prefix.back() != '\n') prefix.push_back('\n');
            content = prefix + includeLine + "\n" + content.substr(pos);
        }
        if (!fs_.write_text(main_path, content)) return {false, "Failed to update " + main_tex};
    }
    return {true, "Added chapter " + name};
}

ComponentResult AddComponentService::add_bib(const std::string& project_dir, const std::string& main_tex, const std::string& bib_name) {
    const std::string bib_path = joinp(project_dir, bib_name);
    if (!fs_.exists(bib_path)) {
        if (!fs_.write_text(bib_path, "@article{example,\n  author = {Author},\n  title = {Title},\n  journal = {Journal},\n  year = {2026}\n}\n")) {
            return {false, "Failed to create " + bib_name};
        }
    }
    const std::string main_path = joinp(project_dir, main_tex);
    std::string content;
    if (!fs_.read_text(main_path, content)) return {false, "Cannot read " + main_tex};
    auto updated = texc::domain::TexAnalyzer::ensure_biblatex(content, bib_name);
    if (updated != content) {
        if (!fs_.write_text(main_path, updated)) return {false, "Failed to update " + main_tex};
    }
    return {true, "Added bibliography " + bib_name};
}

ComponentResult AddComponentService::add_package(const std::string& project_dir, const std::string& package, const std::string& main_tex) {
    if (package.empty()) return {false, "Package name is required"};
    const std::string main_path = joinp(project_dir, main_tex);
    std::string content;
    if (!fs_.read_text(main_path, content)) return {false, "Cannot read " + main_tex};
    auto updated = texc::domain::TexAnalyzer::ensure_package(content, package);
    if (updated == content) return {true, "Package already present: " + package};
    if (!fs_.write_text(main_path, updated)) return {false, "Failed to update " + main_tex};
    return {true, "Added package " + package};
}

ComponentResult AddComponentService::add_figure(const std::string& project_dir, const std::string& image_path, const std::string& assets_dir) {
    if (image_path.empty()) return {false, "Image path is required"};
    if (!fs_.exists(image_path)) return {false, "Image not found: " + image_path};
    const std::string dest_dir = joinp(project_dir, assets_dir);
    if (!fs_.exists(dest_dir)) fs_.create_directories(dest_dir);
    const std::string base = basename_of(image_path);
    const std::string dest = joinp(dest_dir, base);
    if (!fs_.copy_file(image_path, dest)) return {false, "Failed to copy image to assets/"};
    const std::string snippet =
        "\\begin{figure}[h]\n"
        "  \\centering\n"
        "  \\includegraphics[width=0.8\\textwidth]{" + assets_dir + "/" + base + "}\n"
        "  \\caption{" + base + "}\n"
        "  \\label{fig:" + base + "}\n"
        "\\end{figure}\n";
    return {true, snippet};
}

} // namespace texc::app
