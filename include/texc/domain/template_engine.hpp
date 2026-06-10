#pragma once
#include <map>
#include <string>

namespace texc::domain {

class TemplateEngine {
public:
    using Vars = std::map<std::string, std::string>;
    static std::string render(const std::string& input, const Vars& vars);
};

} // namespace texc::domain
