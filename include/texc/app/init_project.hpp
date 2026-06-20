#pragma once
#include "texc/ports/file_system.hpp"
#include <string>

namespace texc::app {

struct InitProjectRequest {
    std::string project_dir;
    std::string compiler = "pdflatex";
};

struct InitProjectResult {
    bool ok = false;
    std::string message;
    std::string main_tex;
};

class InitProjectService {
public:
    explicit InitProjectService(texc::ports::IFileSystem& fs);
    InitProjectResult init(const InitProjectRequest& req);

private:
    texc::ports::IFileSystem& fs_;
};

} // namespace texc::app
