#pragma once
#include "texc/domain/diagnostic.hpp"
#include "texc/domain/project.hpp"
#include "texc/ports/file_system.hpp"
#include "texc/ports/process_runner.hpp"
#include <string>
#include <vector>

namespace texc::app {

struct BuildRequest {
    std::string project_dir;
};

struct BuildResult {
    bool ok = false;
    std::string message;
    std::vector<texc::domain::Diagnostic> diagnostics;
    std::vector<std::string> commands_run;
};

class BuildProjectService {
public:
    BuildProjectService(texc::ports::IFileSystem& fs, texc::ports::IProcessRunner& runner);
    BuildResult build(const BuildRequest& req);

private:
    texc::domain::ProjectConfig load_config(const std::string& project_dir, std::string& error) const;
    texc::ports::ProcessResult run_command(const std::string& command_line, const std::string& cwd, std::vector<std::string>& commands_run);
    texc::ports::ProcessResult run_compiler(const texc::domain::ProjectConfig& cfg, const std::string& project_dir, std::vector<std::string>& commands_run);

    texc::ports::IFileSystem& fs_;
    texc::ports::IProcessRunner& runner_;
};

} // namespace texc::app
