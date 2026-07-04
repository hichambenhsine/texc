#pragma once
#include "adapters/inbound/cli/command.hpp"
#include "adapters/inbound/cli/cli_util.hpp"
#include "texc/app/add_component.hpp"
#include "texc/ports/file_system.hpp"
#include <iostream>

namespace texc::cli {

class AddCommand final : public ICommand {
public:
    AddCommand(texc::app::AddComponentService& svc, texc::ports::IFileSystem& fs)
        : svc_(svc), fs_(fs) {}

    std::string name() const override { return "add"; }
    std::string summary() const override { return "Add a component (section, chapter, bib, pkg, figure)"; }
    std::string usage() const override { return "texc add <section|chapter|bib|pkg|figure> <name|path>"; }
    int execute(const std::vector<std::string>& args) override {
        if (args.size() < 1) { std::cerr << "Usage: " << usage() << "\n"; return 2; }
        const std::string type = args[0];
        std::string project_dir = fs_.current_path();
        std::string err;
        auto cfg = load_project_config(fs_, project_dir, err);
        const std::string main_tex = err.empty() ? cfg.main : "main.tex";

        if (type == "section") {
            if (args.size() < 2) { std::cerr << "Missing section name\n"; return 2; }
            auto r = svc_.add_section(project_dir, args[1], main_tex);
            if (!r.ok) { std::cerr << "Error: " << r.message << "\n"; return 1; }
            std::cout << r.message << "\n";
            return 0;
        }
        if (type == "chapter") {
            if (args.size() < 2) { std::cerr << "Missing chapter name\n"; return 2; }
            auto r = svc_.add_chapter(project_dir, args[1], main_tex);
            if (!r.ok) { std::cerr << "Error: " << r.message << "\n"; return 1; }
            std::cout << r.message << "\n";
            return 0;
        }
        if (type == "bib") {
            auto r = svc_.add_bib(project_dir, main_tex);
            if (!r.ok) { std::cerr << "Error: " << r.message << "\n"; return 1; }
            std::cout << r.message << "\n";
            return 0;
        }
        if (type == "pkg" || type == "package") {
            if (args.size() < 2) { std::cerr << "Missing package name\n"; return 2; }
            auto r = svc_.add_package(project_dir, args[1], main_tex);
            if (!r.ok) { std::cerr << "Error: " << r.message << "\n"; return 1; }
            std::cout << r.message << "\n";
            return 0;
        }
        if (type == "figure") {
            if (args.size() < 2) { std::cerr << "Missing image path\n"; return 2; }
            auto r = svc_.add_figure(project_dir, args[1]);
            if (!r.ok) { std::cerr << "Error: " << r.message << "\n"; return 1; }
            std::cout << r.message << "\n";
            return 0;
        }

        std::cerr << "Unknown add type: " << type << "\n";
        return 2;
    }

private:
    texc::app::AddComponentService& svc_;
    texc::ports::IFileSystem& fs_;
};

} // namespace texc::cli
