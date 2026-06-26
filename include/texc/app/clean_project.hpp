#pragma once
#include "texc/ports/file_system.hpp"
#include <string>
#include <vector>

namespace texc::app {

struct CleanRequest {
    std::string project_dir;
    std::string build_dir = "build";
    bool all = false; // also remove pdf
};

struct CleanResult {
    bool ok = false;
    std::string message;
    std::vector<std::string> removed;
};

class CleanProjectService {
public:
    explicit CleanProjectService(texc::ports::IFileSystem& fs);
    CleanResult clean(const CleanRequest& req);

private:
    texc::ports::IFileSystem& fs_;
};

} // namespace texc::app
