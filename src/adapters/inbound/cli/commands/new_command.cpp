#include "new_command.hpp"
#include <iostream>

namespace texc::cli {

NewCommand::NewCommand(texc::app::CreateProjectService& svc, texc::ports::IFileSystem& fs, NewCommandDefaults defaults)
    : svc_(svc), fs_(fs), defaults_(std::move(defaults)) {}

static bool take_value(const std::vector<std::string>& args, size_t& i, std::string& out) {
    if (i + 1 >= args.size()) return false;
    out = args[++i];
    return true;
}

int NewCommand::execute(const std::vector<std::string>& args) {
    texc::app::CreateProjectRequest req;
    req.root_dir = fs_.current_path();
    req.date = "2026-01-01";
    req.author = defaults_.author;
    req.compiler = defaults_.compiler.empty() ? "pdflatex" : defaults_.compiler;
    if (!defaults_.doc_class.empty()) {
        auto dc = texc::domain::document_class_from_string(defaults_.doc_class);
        if (dc != texc::domain::DocumentClass::Unknown) req.doc_class = dc;
    }

    std::vector<std::string> positional;
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        if (a == "--class") {
            std::string v; if (!take_value(args, i, v)) { std::cerr << "Missing value for --class\n"; return 2; }
            auto dc = texc::domain::document_class_from_string(v);
            if (dc == texc::domain::DocumentClass::Unknown) { std::cerr << "Unknown class: " << v << "\n"; return 2; }
            req.doc_class = dc;
        } else if (a == "--author") {
            std::string v; if (!take_value(args, i, v)) { std::cerr << "Missing value for --author\n"; return 2; }
            req.author = v;
        } else if (a == "--template") {
            std::string v; if (!take_value(args, i, v)) { std::cerr << "Missing value for --template\n"; return 2; }
            req.template_name = v;
        } else if (a == "--compiler") {
            std::string v; if (!take_value(args, i, v)) { std::cerr << "Missing value for --compiler\n"; return 2; }
            req.compiler = v;
        } else if (a == "--sections") {
            while (i + 1 < args.size() && args[i + 1].rfind("--", 0) != 0 && args[i + 1] != "-i") {
                req.sections.push_back(args[++i]);
            }
        } else if (a == "--chapters") {
            while (i + 1 < args.size() && args[i + 1].rfind("--", 0) != 0 && args[i + 1] != "-i") {
                req.chapters.push_back(args[++i]);
            }
        } else if (a == "-i" || a == "--interactive") {
            req.interactive = true;
        } else if (!a.empty() && a[0] == '-') {
            std::cerr << "Unknown option: " << a << "\n";
            return 2;
        } else {
            positional.push_back(a);
        }
    }

    if (!positional.empty()) req.name = positional[0];
    if (req.name.empty() && !req.interactive) {
        std::cerr << "Usage: " << usage() << "\n";
        return 2;
    }

    auto res = svc_.create(req);
    if (!res.ok) {
        std::cerr << "Error: " << res.message << "\n";
        return 1;
    }
    std::cout << res.message << "\n";
    return 0;
}

} // namespace texc::cli
