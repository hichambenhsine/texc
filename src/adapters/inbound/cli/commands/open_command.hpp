#pragma once
#include "adapters/inbound/cli/command.hpp"
#include "adapters/inbound/cli/cli_util.hpp"
#include "texc/app/open_service.hpp"
#include "texc/ports/file_system.hpp"
#include <iostream>

namespace texc::cli {

class OpenCommand final : public ICommand {
public:
    OpenCommand(texc::app::OpenPdfService& svc, texc::ports::IFileSystem& fs) : svc_(svc), fs_(fs) {}
    std::string name() const override { return "open"; }
    std::string summary() const override { return "Open the built PDF"; }
    std::string usage() const override { return "texc open"; }
    int execute(const std::vector<std::string>& args) override {
        if (!args.empty()) { std::cerr << "Usage: " << usage() << "\n"; return 2; }
        std::string err; auto cfg = load_project_config(fs_, fs_.current_path(), err);
        std::string main = err.empty() ? cfg.main : "main.tex";
        std::string build_dir = err.empty() ? cfg.build_dir : "build";
        auto r = svc_.open(fs_.current_path(), main, build_dir);
        if (!r.ok) { std::cerr << "Error: " << r.message << "\n"; return 1; }
        std::cout << r.message << "\n";
        return 0;
    }
private:
    texc::app::OpenPdfService& svc_;
    texc::ports::IFileSystem& fs_;
};

} // namespace texc::cli
