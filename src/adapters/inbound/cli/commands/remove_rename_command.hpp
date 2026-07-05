#pragma once
#include "adapters/inbound/cli/command.hpp"
#include "adapters/inbound/cli/cli_util.hpp"
#include "texc/app/manage_component.hpp"
#include "texc/ports/file_system.hpp"
#include <iostream>

namespace texc::cli {

class RemoveCommand final : public ICommand {
public:
    RemoveCommand(texc::app::RemoveComponentService& svc, texc::ports::IFileSystem& fs)
        : svc_(svc), fs_(fs) {}
    std::string name() const override { return "remove"; }
    std::string summary() const override { return "Remove a component (section, chapter)"; }
    std::string usage() const override { return "texc remove <section|chapter> <name>"; }
    int execute(const std::vector<std::string>& args) override {
        if (args.size() < 2) { std::cerr << "Usage: " << usage() << "\n"; return 2; }
        std::string err; auto cfg = load_project_config(fs_, fs_.current_path(), err);
        const std::string main_tex = err.empty() ? cfg.main : "main.tex";
        if (args[0] == "section") {
            auto r = svc_.remove_section(fs_.current_path(), args[1], main_tex);
            if (!r.ok) { std::cerr << "Error: " << r.message << "\n"; return 1; }
            std::cout << r.message << "\n"; return 0;
        }
        if (args[0] == "chapter") {
            auto r = svc_.remove_chapter(fs_.current_path(), args[1], main_tex);
            if (!r.ok) { std::cerr << "Error: " << r.message << "\n"; return 1; }
            std::cout << r.message << "\n"; return 0;
        }
        std::cerr << "Unknown remove type: " << args[0] << "\n"; return 2;
    }
private:
    texc::app::RemoveComponentService& svc_;
    texc::ports::IFileSystem& fs_;
};

class RenameCommand final : public ICommand {
public:
    RenameCommand(texc::app::RenameComponentService& svc, texc::ports::IFileSystem& fs)
        : svc_(svc), fs_(fs) {}
    std::string name() const override { return "rename"; }
    std::string summary() const override { return "Rename a component (section, chapter)"; }
    std::string usage() const override { return "texc rename <section|chapter> <old> <new>"; }
    int execute(const std::vector<std::string>& args) override {
        if (args.size() < 3) { std::cerr << "Usage: " << usage() << "\n"; return 2; }
        std::string err; auto cfg = load_project_config(fs_, fs_.current_path(), err);
        const std::string main_tex = err.empty() ? cfg.main : "main.tex";
        if (args[0] == "section") {
            auto r = svc_.rename_section(fs_.current_path(), args[1], args[2], main_tex);
            if (!r.ok) { std::cerr << "Error: " << r.message << "\n"; return 1; }
            std::cout << r.message << "\n"; return 0;
        }
        if (args[0] == "chapter") {
            auto r = svc_.rename_chapter(fs_.current_path(), args[1], args[2], main_tex);
            if (!r.ok) { std::cerr << "Error: " << r.message << "\n"; return 1; }
            std::cout << r.message << "\n"; return 0;
        }
        std::cerr << "Unknown rename type: " << args[0] << "\n"; return 2;
    }
private:
    texc::app::RenameComponentService& svc_;
    texc::ports::IFileSystem& fs_;
};

} // namespace texc::cli
