#pragma once
#include "adapters/inbound/cli/command.hpp"
#include "texc/app/create_project.hpp"
#include "texc/ports/file_system.hpp"
#include <memory>

namespace texc::cli {

class NewCommand final : public ICommand {
public:
    NewCommand(texc::app::CreateProjectService& svc, texc::ports::IFileSystem& fs);
    std::string name() const override { return "new"; }
    std::string summary() const override { return "Create a new LaTeX project"; }
    std::string usage() const override { return "texc new <name> [--class <class>] [--sections <...>] [--chapters <...>] [--author <name>] [--template <name>] [-i|--interactive]"; }
    int execute(const std::vector<std::string>& args) override;
private:
    texc::app::CreateProjectService& svc_;
    texc::ports::IFileSystem& fs_;
};

} // namespace texc::cli
