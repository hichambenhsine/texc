#pragma once
#include <string>
#include <vector>

namespace texc::ports {

struct ProcessResult {
    int exit_code = -1;
    std::string output; // combined stdout/stderr
};

struct ProcessSpec {
    std::string program;
    std::vector<std::string> args;
    std::string working_directory;
};

class IProcessRunner {
public:
    virtual ~IProcessRunner() = default;
    virtual ProcessResult run(const ProcessSpec& spec) = 0;
};

} // namespace texc::ports
