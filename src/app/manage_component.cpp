#include "texc/app/manage_component.hpp"
#include "texc/domain/tex_analyzer.hpp"

namespace texc::app {

static std::string j(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/' || a.back() == '\\') return a + "/" + b;
    return a + "/" + b;
}

RemoveComponentService::RemoveComponentService(texc::ports::IFileSystem& fs) : fs_(fs) {}

ComponentResult2 RemoveComponentService::remove_section(const std::string& project_dir, const std::string& name, const std::string& main_tex) {
    if (name.empty()) return {false, "Section name is required"};
    const std::string rel = "sections/" + name + ".tex";
    const std::string file = j(project_dir, rel);
    const std::string main_path = j(project_dir, main_tex);
    std::string content;
    if (!fs_.read_text(main_path, content)) return {false, "Cannot read " + main_tex};
    auto updated = texc::domain::TexAnalyzer::remove_input(content, rel);
    if (updated != content) {
        if (!fs_.write_text(main_path, updated)) return {false, "Failed to update " + main_tex};
    }
    if (fs_.exists(file)) fs_.remove_file(file);
    return {true, "Removed section " + name};
}

ComponentResult2 RemoveComponentService::remove_chapter(const std::string& project_dir, const std::string& name, const std::string& main_tex) {
    if (name.empty()) return {false, "Chapter name is required"};
    const std::string rel = "chapters/" + name + ".tex";
    const std::string file = j(project_dir, rel);
    const std::string main_path = j(project_dir, main_tex);
    std::string content;
    if (!fs_.read_text(main_path, content)) return {false, "Cannot read " + main_tex};
    auto updated = texc::domain::TexAnalyzer::remove_input(content, rel);
    // also remove include form without .tex
    updated = texc::domain::TexAnalyzer::remove_input(updated, "chapters/" + name);
    if (updated != content) {
        if (!fs_.write_text(main_path, updated)) return {false, "Failed to update " + main_tex};
    }
    if (fs_.exists(file)) fs_.remove_file(file);
    return {true, "Removed chapter " + name};
}

RenameComponentService::RenameComponentService(texc::ports::IFileSystem& fs) : fs_(fs) {}

ComponentResult2 RenameComponentService::rename_section(const std::string& project_dir, const std::string& old_name, const std::string& new_name, const std::string& main_tex) {
    if (old_name.empty() || new_name.empty()) return {false, "Section names are required"};
    const std::string old_rel = "sections/" + old_name + ".tex";
    const std::string new_rel = "sections/" + new_name + ".tex";
    const std::string old_file = j(project_dir, old_rel);
    const std::string new_file = j(project_dir, new_rel);
    if (!fs_.exists(old_file)) return {false, "Section not found: " + old_name};
    std::string content;
    if (!fs_.read_text(old_file, content)) return {false, "Cannot read section file"};
    if (!fs_.write_text(new_file, content)) return {false, "Cannot write new section file"};
    fs_.remove_file(old_file);

    const std::string main_path = j(project_dir, main_tex);
    std::string main;
    if (!fs_.read_text(main_path, main)) return {false, "Cannot read " + main_tex};
    auto updated = texc::domain::TexAnalyzer::rename_input(main, old_rel, new_rel);
    if (updated != main) fs_.write_text(main_path, updated);
    return {true, "Renamed section " + old_name + " to " + new_name};
}

ComponentResult2 RenameComponentService::rename_chapter(const std::string& project_dir, const std::string& old_name, const std::string& new_name, const std::string& main_tex) {
    if (old_name.empty() || new_name.empty()) return {false, "Chapter names are required"};
    const std::string old_rel = "chapters/" + old_name + ".tex";
    const std::string new_rel = "chapters/" + new_name + ".tex";
    const std::string old_file = j(project_dir, old_rel);
    const std::string new_file = j(project_dir, new_rel);
    if (!fs_.exists(old_file)) return {false, "Chapter not found: " + old_name};
    std::string content;
    if (!fs_.read_text(old_file, content)) return {false, "Cannot read chapter file"};
    if (!fs_.write_text(new_file, content)) return {false, "Cannot write new chapter file"};
    fs_.remove_file(old_file);

    const std::string main_path = j(project_dir, main_tex);
    std::string main;
    if (!fs_.read_text(main_path, main)) return {false, "Cannot read " + main_tex};
    auto updated = texc::domain::TexAnalyzer::rename_input(main, old_rel, new_rel);
    // also handle include without .tex
    updated = texc::domain::TexAnalyzer::rename_input(updated, "chapters/" + old_name, "chapters/" + new_name);
    if (updated != main) fs_.write_text(main_path, updated);
    return {true, "Renamed chapter " + old_name + " to " + new_name};
}

} // namespace texc::app
