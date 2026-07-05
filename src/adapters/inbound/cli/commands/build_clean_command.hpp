#pragma once
#include "adapters/inbound/cli/command.hpp"
#include "adapters/inbound/cli/cli_util.hpp"
#include "texc/app/build_project.hpp"
#include "texc/app/clean_project.hpp"
#include "texc/ports/console.hpp"
#include "texc/ports/file_system.hpp"
#include <iostream>

namespace texc::cli {

class BuildCommand final : public ICommand {
public:
    BuildCommand(texc::app::BuildProjectService& svc, texc::ports::IFileSystem& fs, texc::ports::IConsole& console)
        : svc_(svc), fs_(fs), console_(console) {}
    std::string name() const override { return "build"; }
    std::string summary() const override { return "Build the LaTeX project"; }
    std::string usage() const override { return "texc build"; }
    int execute(const std::vector<std::string>& args) override {
        if (!args.empty()) { std::cerr << "Usage: " << usage() << "\n"; return 2; }
        auto res = svc_.build({fs_.current_path()});
        for (const auto& d : res.diagnostics) {
            std::string sev = texc::domain::to_string(d.severity);
            std::string color = (d.severity == texc::domain::Severity::Error) ? "\033[31m" : (d.severity == texc::domain::Severity::Warning ? "\033[33m" : "\033[36m");
            std::string reset = "\033[0m";
            std::string loc;
            if (!d.file.empty()) {
                loc = d.file;
                if (d.line > 0) loc += ":" + std::to_string(d.line);
                loc += ": ";
            }
            console_.write_err(color + sev + reset + ": " + loc + d.message + "\n");
        }
        if (res.ok) {
            console_.write_out("Build succeeded.\n");
            return 0;
        }
        console_.write_err("Build failed: " + res.message + "\n");
        return 1;
    }
private:
    texc::app::BuildProjectService& svc_;
    texc::ports::IFileSystem& fs_;
    texc::ports::IConsole& console_;
};

class CleanCommand final : public ICommand {
public:
    CleanCommand(texc::app::CleanProjectService& svc, texc::ports::IFileSystem& fs)
        : svc_(svc), fs_(fs) {}
    std::string name() const override { return "clean"; }
    std::string summary() const override { return "Remove LaTeX auxiliary files"; }
    std::string usage() const override { return "texc clean [--all]"; }
    int execute(const std::vector<std::string>& args) override {
        bool all = false;
        for (const auto& a : args) {
            if (a == "--all") all = true;
            else { std::cerr << "Unknown option: " << a << "\n"; return 2; }
        }
        std::string err; auto cfg = load_project_config(fs_, fs_.current_path(), err);
        std::string build_dir = err.empty() ? cfg.build_dir : "build";
        auto res = svc_.clean({fs_.current_path(), build_dir, all});
        if (!res.ok) { std::cerr << "Error: " << res.message << "\n"; return 1; }
        std::cout << res.message << "\n";
        return 0;
    }
private:
    texc::app::CleanProjectService& svc_;
    texc::ports::IFileSystem& fs_;
};

} // namespace texc::cli
