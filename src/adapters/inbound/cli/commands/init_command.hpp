#pragma once
#include "adapters/inbound/cli/command.hpp"
#include "texc/app/init_project.hpp"
#include "texc/ports/file_system.hpp"

namespace texc::cli {

class InitCommand final : public ICommand {
public:
    InitCommand(texc::app::InitProjectService& svc, texc::ports::IFileSystem& fs);
    std::string name() const override { return "init"; }
    std::string summary() const override { return "Initialize texc.toml in an existing directory"; }
    std::string usage() const override { return "texc init [--compiler <name>]"; }
    int execute(const std::vector<std::string>& args) override;
private:
    texc::app::InitProjectService& svc_;
    texc::ports::IFileSystem& fs_;
};

} // namespace texc::cli
