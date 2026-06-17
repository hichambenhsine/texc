#include "texc/adapters/outbound/disk_template_source.hpp"
#include "texc/domain/toml_parser.hpp"
#include <algorithm>

namespace texc::adapters {

namespace {

std::string article_tpl() {
    return "\\documentclass{{{CLASS}}}\n"
           "\\usepackage[utf8]{inputenc}\n"
           "\\usepackage[T1]{fontenc}\n"
           "\\usepackage{lmodern}\n"
           "\\usepackage{graphicx}\n"
           "\\usepackage{hyperref}\n"
           "\n"
           "\\title{{{TITLE}}}\n"
           "\\author{{{AUTHOR}}}\n"
           "\\date{{{DATE}}}\n"
           "\n"
           "\\begin{document}\n"
           "\\maketitle\n"
           "\n"
           "% Project: {{PROJECT_NAME}}\n"
           "\n"
           "\\end{document}\n";
}

std::string report_tpl() {
    return "\\documentclass{{{CLASS}}}\n"
           "\\usepackage[utf8]{inputenc}\n"
           "\\usepackage[T1]{fontenc}\n"
           "\\usepackage{lmodern}\n"
           "\\usepackage{graphicx}\n"
           "\\usepackage{hyperref}\n"
           "\n"
           "\\title{{{TITLE}}}\n"
           "\\author{{{AUTHOR}}}\n"
           "\\date{{{DATE}}}\n"
           "\n"
           "\\begin{document}\n"
           "\\maketitle\n"
           "\\tableofcontents\n"
           "\n"
           "% Project: {{PROJECT_NAME}}\n"
           "\n"
           "\\end{document}\n";
}

std::string book_tpl() {
    return "\\documentclass{{{CLASS}}}\n"
           "\\usepackage[utf8]{inputenc}\n"
           "\\usepackage[T1]{fontenc}\n"
           "\\usepackage{lmodern}\n"
           "\\usepackage{graphicx}\n"
           "\\usepackage{hyperref}\n"
           "\n"
           "\\title{{{TITLE}}}\n"
           "\\author{{{AUTHOR}}}\n"
           "\\date{{{DATE}}}\n"
           "\n"
           "\\begin{document}\n"
           "\\frontmatter\n"
           "\\maketitle\n"
           "\\tableofcontents\n"
           "\\mainmatter\n"
           "\n"
           "% Project: {{PROJECT_NAME}}\n"
           "\n"
           "\\backmatter\n"
           "\\end{document}\n";
}

std::string beamer_tpl() {
    return "\\documentclass{{{CLASS}}}\n"
           "\\usepackage[utf8]{inputenc}\n"
           "\\usepackage[T1]{fontenc}\n"
           "\\usepackage{lmodern}\n"
           "\\usetheme{Madrid}\n"
           "\n"
           "\\title{{{TITLE}}}\n"
           "\\author{{{AUTHOR}}}\n"
           "\\date{{{DATE}}}\n"
           "\n"
           "\\begin{document}\n"
           "\n"
           "\\begin{frame}\n"
           "  \\titlepage\n"
           "\\end{frame}\n"
           "\n"
           "% Project: {{PROJECT_NAME}}\n"
           "\n"
           "\\begin{frame}{{{TITLE}}}\n"
           "  \\begin{itemize}\n"
           "    \\item First point\n"
           "  \\end{itemize}\n"
           "\\end{frame}\n"
           "\n"
           "\\end{document}\n";
}

std::string letter_tpl() {
    return "\\documentclass{{{CLASS}}}\n"
           "\\usepackage[utf8]{inputenc}\n"
           "\\usepackage[T1]{fontenc}\n"
           "\\usepackage{lmodern}\n"
           "\n"
           "\\signature{{{AUTHOR}}}\n"
           "\\date{{{DATE}}}\n"
           "\n"
           "\\begin{document}\n"
           "\n"
           "\\begin{letter}{Recipient\\\\Address\\\\City}\n"
           "\\opening{Dear Recipient,}\n"
           "\n"
           "% Project: {{PROJECT_NAME}}\n"
           "\n"
           "Your message here.\n"
           "\n"
           "\\closing{Sincerely,}\n"
           "\\end{letter}\n"
           "\n"
           "\\end{document}\n";
}

std::string cv_tpl() {
    return "\\documentclass{{{CLASS}}}\n"
           "\\usepackage[utf8]{inputenc}\n"
           "\\usepackage[T1]{fontenc}\n"
           "\\usepackage{lmodern}\n"
           "\\usepackage{hyperref}\n"
           "\n"
           "\\name{{{AUTHOR}}}\n"
           "\\date{{{DATE}}}\n"
           "\n"
           "\\begin{document}\n"
           "\n"
           "\\begin{center}\n"
           "{\\LARGE {{AUTHOR}}}\\\\[4pt]\n"
           "{\\large {{TITLE}}}\n"
           "\\end{center}\n"
           "\n"
           "% Project: {{PROJECT_NAME}}\n"
           "\n"
           "\\section*{Experience}\n"
           "\\begin{itemize}\n"
           "  \\item Role --- Organization\n"
           "\\end{itemize}\n"
           "\n"
           "\\section*{Education}\n"
           "\\begin{itemize}\n"
           "  \\item Degree --- Institution\n"
           "\\end{itemize}\n"
           "\n"
           "\\end{document}\n";
}

} // namespace

DiskTemplateSource::DiskTemplateSource(texc::ports::IFileSystem& fs, std::string user_templates_dir)
    : fs_(fs), user_templates_dir_(std::move(user_templates_dir)) {}

std::vector<std::string> DiskTemplateSource::builtin_names() {
    return {"article", "report", "book", "beamer", "letter", "cv"};
}

std::optional<std::string> DiskTemplateSource::load_builtin(const std::string& name) const {
    if (name == "article") return article_tpl();
    if (name == "report") return report_tpl();
    if (name == "book") return book_tpl();
    if (name == "beamer") return beamer_tpl();
    if (name == "letter") return letter_tpl();
    if (name == "cv") return cv_tpl();
    return std::nullopt;
}

std::optional<std::string> DiskTemplateSource::load_user(const std::string& name) const {
    if (user_templates_dir_.empty()) return std::nullopt;
    const std::string dir = user_templates_dir_ + "/" + name;
    // look for main.tex or template.tex
    const std::string candidates[] = {dir + "/main.tex", dir + "/template.tex"};
    for (const auto& p : candidates) {
        std::string content;
        if (fs_.read_text(p, content)) return content;
    }
    return std::nullopt;
}

std::optional<std::string> DiskTemplateSource::load_template(const std::string& name) const {
    // User templates override/extend: check user first? Spec says "user templates discovered..."
    // Prefer user template if it exists, else builtin.
    auto user = load_user(name);
    if (user.has_value()) return user;
    return load_builtin(name);
}

std::vector<texc::ports::TemplateInfo> DiskTemplateSource::list_templates() const {
    std::vector<texc::ports::TemplateInfo> out;
    for (const auto& name : builtin_names()) {
        out.push_back({name, "Built-in " + name + " template", "builtin"});
    }

    if (!user_templates_dir_.empty() && fs_.exists(user_templates_dir_) && fs_.is_directory(user_templates_dir_)) {
        auto nodes = fs_.list_directory(user_templates_dir_);
        for (const auto& n : nodes) {
            if (!n.is_directory) continue;
            // Avoid duplicating a builtin name; mark as user override.
            bool is_builtin = false;
            for (auto& existing : out) {
                if (existing.name == n.name) {
                    existing.source = "user";
                    existing.description = "User template (overrides built-in)";
                    // try reading description from template.toml
                    std::string tomlText;
                    if (fs_.read_text(user_templates_dir_ + "/" + n.name + "/template.toml", tomlText)) {
                        try {
                            auto t = texc::domain::TomlParser::parse(tomlText);
                            auto it = t.find("description");
                            if (it != t.end() && it->second.is_string()) existing.description = it->second.as_string();
                        } catch (...) {}
                    }
                    is_builtin = true;
                    break;
                }
            }
            if (is_builtin) continue;

            std::string desc = "User template";
            std::string tomlText;
            if (fs_.read_text(user_templates_dir_ + "/" + n.name + "/template.toml", tomlText)) {
                try {
                    auto t = texc::domain::TomlParser::parse(tomlText);
                    auto it = t.find("description");
                    if (it != t.end() && it->second.is_string()) desc = it->second.as_string();
                } catch (...) {
                    // ignore malformed template.toml
                }
            }
            out.push_back({n.name, desc, "user"});
        }
    }

    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    return out;
}

} // namespace texc::adapters
