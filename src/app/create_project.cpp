#include "texc/app/create_project.hpp"
#include "texc/domain/template_engine.hpp"
#include "texc/domain/tex_analyzer.hpp"
#include "texc/domain/toml_parser.hpp"

namespace texc::app {

static std::string join_path(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/' || a.back() == '\\') return a + b;
    return a + "/" + b;
}

std::string make_texc_toml(const texc::domain::ProjectConfig& cfg) {
    texc::domain::TomlTable t;
    t["name"] = texc::domain::TomlValue(cfg.name);
    t["doc_class"] = texc::domain::TomlValue(texc::domain::to_string(cfg.doc_class));
    t["compiler"] = texc::domain::TomlValue(cfg.compiler);
    t["main"] = texc::domain::TomlValue(cfg.main);
    t["build_dir"] = texc::domain::TomlValue(cfg.build_dir);
    texc::domain::TomlArray flags;
    for (const auto& f : cfg.extra_flags) flags.push_back(texc::domain::TomlValue(f));
    texc::domain::TomlArray pre;
    for (const auto& p : cfg.pre_build) pre.push_back(texc::domain::TomlValue(p));
    texc::domain::TomlArray post;
    for (const auto& p : cfg.post_build) post.push_back(texc::domain::TomlValue(p));
    t["extra_flags"] = texc::domain::TomlValue(flags);
    t["pre_build"] = texc::domain::TomlValue(pre);
    t["post_build"] = texc::domain::TomlValue(post);
    return texc::domain::TomlParser::serialize(t);
}

CreateProjectService::CreateProjectService(texc::ports::IFileSystem& fs,
                                           texc::ports::ITemplateSource& templates,
                                           texc::ports::IConsole& console)
    : fs_(fs), templates_(templates), console_(console) {}

CreateProjectResult CreateProjectService::create(const CreateProjectRequest& req) {
    CreateProjectRequest r = req;
    if (r.interactive) {
        console_.write_out("Project name [" + (r.name.empty() ? "myproject" : r.name) + "]: ");
        std::string line;
        if (console_.read_line(line) && !line.empty()) r.name = line;
        console_.write_out("Author [" + (r.author.empty() ? "" : r.author) + "]: ");
        if (console_.read_line(line) && !line.empty()) r.author = line;
        console_.write_out("Document class (article/report/book/beamer/letter/cv) [" + texc::domain::to_string(r.doc_class) + "]: ");
        if (console_.read_line(line) && !line.empty()) {
            auto cls = texc::domain::document_class_from_string(line);
            if (cls != texc::domain::DocumentClass::Unknown) r.doc_class = cls;
        }
        console_.write_out("Template [" + (r.template_name.empty() ? texc::domain::default_template_for(r.doc_class) : r.template_name) + "]: ");
        if (console_.read_line(line) && !line.empty()) r.template_name = line;
    }

    if (r.name.empty()) return {false, "Project name is required", ""};
    if (r.root_dir.empty()) return {false, "Root directory is required", ""};

    if (r.template_name.empty()) r.template_name = texc::domain::default_template_for(r.doc_class);

    const std::string project_dir = join_path(r.root_dir, r.name);
    if (fs_.exists(project_dir)) {
        return {false, "Target directory already exists: " + project_dir, project_dir};
    }

    auto tpl = templates_.load_template(r.template_name);
    if (!tpl.has_value()) {
        // fallback to article built-in
        tpl = templates_.load_template("article");
        if (!tpl.has_value()) return {false, "Template not found: " + r.template_name, project_dir};
    }

    if (!fs_.create_directories(project_dir)) return {false, "Failed to create project directory", project_dir};
    fs_.create_directories(join_path(project_dir, "sections"));
    fs_.create_directories(join_path(project_dir, "chapters"));
    fs_.create_directories(join_path(project_dir, "assets"));
    fs_.create_directories(join_path(project_dir, "build"));

    texc::domain::TemplateEngine::Vars vars;
    vars["TITLE"] = r.name;
    vars["AUTHOR"] = r.author;
    vars["DATE"] = r.date;
    vars["CLASS"] = texc::domain::to_string(r.doc_class);
    vars["PROJECT_NAME"] = r.name;

    std::string main_tex = texc::domain::TemplateEngine::render(*tpl, vars);

    // Apply sections/chapters
    for (const auto& s : r.sections) {
        const std::string secPath = "sections/" + s + ".tex";
        fs_.write_text(join_path(project_dir, secPath), "\\section{" + s + "}\n\n");
        main_tex = texc::domain::TexAnalyzer::ensure_input(main_tex, secPath);
    }
    for (const auto& c : r.chapters) {
        const std::string chFile = "chapters/" + c + ".tex";
        fs_.write_text(join_path(project_dir, chFile), "\\chapter{" + c + "}\n\n");
        // Use include for chapters
        const std::string includeLine = "\\include{chapters/" + c + "}";
        if (main_tex.find(includeLine) == std::string::npos) {
            auto pos = main_tex.rfind("\\end{document}");
            if (pos == std::string::npos) main_tex += includeLine + "\n";
            else {
                std::string prefix = main_tex.substr(0, pos);
                if (!prefix.empty() && prefix.back() != '\n') prefix.push_back('\n');
                main_tex = prefix + includeLine + "\n" + main_tex.substr(pos);
            }
        }
    }

    fs_.write_text(join_path(project_dir, "main.tex"), main_tex);

    const std::string gitignore =
        "build/\n*.aux\n*.log\n*.toc\n*.out\n*.fls\n*.fdb_latexmk\n*.synctex.gz\n*.bbl\n*.blg\n*.bcf\n*.run.xml\n*.nav\n*.snm\n*.vrb\n";
    fs_.write_text(join_path(project_dir, ".gitignore"), gitignore);

    texc::domain::ProjectConfig cfg;
    cfg.name = r.name;
    cfg.doc_class = r.doc_class;
    cfg.compiler = r.compiler.empty() ? "pdflatex" : r.compiler;
    cfg.main = "main.tex";
    cfg.build_dir = "build";
    fs_.write_text(join_path(project_dir, "texc.toml"), make_texc_toml(cfg));

    return {true, "Created project " + r.name, project_dir};
}

} // namespace texc::app

