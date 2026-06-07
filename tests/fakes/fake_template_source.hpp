#pragma once
#include "texc/ports/template_source.hpp"
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace texc::test {

class FakeTemplateSource final : public texc::ports::ITemplateSource {
public:
    void add(const std::string& name, const std::string& content, const std::string& source = "builtin", const std::string& desc = "") {
        templates_[name] = content;
        infos_.push_back({name, desc, source});
    }

    std::optional<std::string> load_template(const std::string& name) const override {
        auto it = templates_.find(name);
        if (it == templates_.end()) return std::nullopt;
        return it->second;
    }

    std::vector<texc::ports::TemplateInfo> list_templates() const override { return infos_; }

private:
    std::map<std::string, std::string> templates_;
    std::vector<texc::ports::TemplateInfo> infos_;
};

} // namespace texc::test
