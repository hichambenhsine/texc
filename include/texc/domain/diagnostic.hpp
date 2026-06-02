#pragma once
#include <string>
#include <vector>

namespace texc::domain {

enum class Severity { Error, Warning, Info };

struct Diagnostic {
    Severity severity = Severity::Error;
    std::string file;
    int line = 0;
    std::string message;
};

std::string to_string(Severity s);

} // namespace texc::domain
