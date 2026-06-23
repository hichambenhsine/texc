#pragma once
#include "texc/ports/file_system.hpp"
#include <string>

namespace texc::app {

struct ComponentResult2 {
    bool ok = false;
    std::string message;
};

class RemoveComponentService {
public:
    explicit RemoveComponentService(texc::ports::IFileSystem& fs);
    ComponentResult2 remove_section(const std::string& project_dir, const std::string& name, const std::string& main_tex = "main.tex");
    ComponentResult2 remove_chapter(const std::string& project_dir, const std::string& name, const std::string& main_tex = "main.tex");

private:
    texc::ports::IFileSystem& fs_;
};

class RenameComponentService {
public:
    explicit RenameComponentService(texc::ports::IFileSystem& fs);
    ComponentResult2 rename_section(const std::string& project_dir, const std::string& old_name, const std::string& new_name, const std::string& main_tex = "main.tex");
    ComponentResult2 rename_chapter(const std::string& project_dir, const std::string& old_name, const std::string& new_name, const std::string& main_tex = "main.tex");

private:
    texc::ports::IFileSystem& fs_;
};

} // namespace texc::app
