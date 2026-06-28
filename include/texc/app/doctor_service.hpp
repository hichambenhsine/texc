#pragma once
#include "texc/ports/process_runner.hpp"
#include <string>
#include <vector>

namespace texc::app {

struct ToolStatus {
    std::string name;
    bool found = false;
    std::string version;
};

struct DoctorResult {
    bool ok = false;
    std::vector<ToolStatus> tools;
};

class DoctorService {
public:
    explicit DoctorService(texc::ports::IProcessRunner& runner);
    DoctorResult check() const;

private:
    texc::ports::IProcessRunner& runner_;
};

} // namespace texc::app
