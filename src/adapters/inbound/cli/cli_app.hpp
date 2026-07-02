#pragma once
#include "command_registry.hpp"
#include "texc/ports/console.hpp"
#include "texc/ports/file_system.hpp"
#include "texc/ports/process_runner.hpp"
#include <string>
#include <vector>

namespace texc::cli {

class CliApp {
public:
    CliApp(CommandRegistry& registry,
           texc::ports::IConsole& console,
           texc::ports::IProcessRunner& runner,
           texc::ports::IFileSystem& fs,
           std::string plugins_dir = "",
           std::string path_env = "");

    int run(const std::vector<std::string>& argv);

    std::string version() const;
    std::string help_text() const;

private:
    int try_external(const std::string& name, const std::vector<std::string>& args);

    CommandRegistry& registry_;
    texc::ports::IConsole& console_;
    texc::ports::IProcessRunner& runner_;
    texc::ports::IFileSystem& fs_;
    std::string plugins_dir_;
    std::string path_env_;
};

} // namespace texc::cli
