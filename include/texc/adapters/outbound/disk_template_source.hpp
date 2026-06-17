#pragma once
#include "texc/ports/file_system.hpp"
#include "texc/ports/template_source.hpp"
#include <string>

namespace texc::adapters {

class DiskTemplateSource final : public texc::ports::ITemplateSource {
public:
    explicit DiskTemplateSource(texc::ports::IFileSystem& fs, std::string user_templates_dir = "");

    std::optional<std::string> load_template(const std::string& name) const override;
    std::vector<texc::ports::TemplateInfo> list_templates() const override;

    // Exposes built-in names for validation.
    static std::vector<std::string> builtin_names();

private:
    std::optional<std::string> load_builtin(const std::string& name) const;
    std::optional<std::string> load_user(const std::string& name) const;

    texc::ports::IFileSystem& fs_;
    std::string user_templates_dir_;
};

} // namespace texc::adapters
