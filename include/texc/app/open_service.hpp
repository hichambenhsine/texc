#pragma once
#include "texc/ports/file_system.hpp"
#include "texc/ports/process_runner.hpp"
#include <string>

namespace texc::app {

struct OpenResult {
    bool ok = false;
    std::string message;
};

class OpenPdfService {
public:
    OpenPdfService(texc::ports::IFileSystem& fs, texc::ports::IProcessRunner& runner);
    OpenResult open(const std::string& project_dir, const std::string& main_tex = "main.tex", const std::string& build_dir = "build") const;

private:
    texc::ports::IFileSystem& fs_;
    texc::ports::IProcessRunner& runner_;
};

} // namespace texc::app
