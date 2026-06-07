#pragma once
#include <optional>
#include <string>
#include <vector>

namespace texc::ports {

struct TemplateInfo {
    std::string name;
    std::string description;
    std::string source; // "builtin" or "user"
};

class ITemplateSource {
public:
    virtual ~ITemplateSource() = default;
    virtual std::optional<std::string> load_template(const std::string& name) const = 0;
    virtual std::vector<TemplateInfo> list_templates() const = 0;
};

} // namespace texc::ports
