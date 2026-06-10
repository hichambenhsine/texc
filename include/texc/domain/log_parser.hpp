#pragma once
#include "texc/domain/diagnostic.hpp"
#include <string>
#include <vector>

namespace texc::domain {

class LogParser {
public:
    static std::vector<Diagnostic> parse(const std::string& log_text);
    static bool needs_rerun(const std::string& log_text);
    static bool needs_biber(const std::string& log_text);
    static bool needs_bibtex(const std::string& log_text);
};

} // namespace texc::domain
