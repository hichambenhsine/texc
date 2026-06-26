#include "texc/app/build_project.hpp"
#include "texc/domain/log_parser.hpp"
#include "texc/domain/toml_parser.hpp"

#include <sstream>

namespace texc::app {

static std::string j(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/' || a.back() == '\\') return a + "/" + b;
    return a + "/" + b;
}

static std::string shell_basename_no_ext(const std::string& name) {
    auto slash = name.find_last_of("/\\");
    std::string base = (slash == std::string::npos) ? name : name.substr(slash + 1);
    auto dot = base.rfind('.');
    if (dot == std::string::npos) return base;
    return base.substr(0, dot);
}

BuildProjectService::BuildProjectService(texc::ports::IFileSystem& fs, texc::ports::IProcessRunner& runner)
    : fs_(fs), runner_(runner) {}

texc::domain::ProjectConfig BuildProjectService::load_config(const std::string& project_dir, std::string& error) const {
    texc::domain::ProjectConfig cfg;
    const std::string toml_path = j(project_dir, "texc.toml");
    std::string text;
    if (!fs_.read_text(toml_path, text)) {
        error = "Cannot read texc.toml in " + project_dir;
        return cfg;
    }
    try {
        auto t = texc::domain::TomlParser::parse(text);
        if (t.count("name") && t["name"].is_string()) cfg.name = t["name"].as_string();
        if (t.count("compiler") && t["compiler"].is_string()) cfg.compiler = t["compiler"].as_string();
        if (t.count("main") && t["main"].is_string()) cfg.main = t["main"].as_string();
        if (t.count("build_dir") && t["build_dir"].is_string()) cfg.build_dir = t["build_dir"].as_string();
        if (t.count("doc_class") && t["doc_class"].is_string()) cfg.doc_class = texc::domain::document_class_from_string(t["doc_class"].as_string());
        if (t.count("extra_flags") && t["extra_flags"].is_array()) {
            for (const auto& v : t["extra_flags"].as_array()) if (v.is_string()) cfg.extra_flags.push_back(v.as_string());
        }
        if (t.count("pre_build") && t["pre_build"].is_array()) {
            for (const auto& v : t["pre_build"].as_array()) if (v.is_string()) cfg.pre_build.push_back(v.as_string());
        }
        if (t.count("post_build") && t["post_build"].is_array()) {
            for (const auto& v : t["post_build"].as_array()) if (v.is_string()) cfg.post_build.push_back(v.as_string());
        }
    } catch (const std::exception& e) {
        error = std::string("Failed to parse texc.toml: ") + e.what();
    }
    return cfg;
}

static std::vector<std::string> split_command(const std::string& cmd) {
    // Simple shell-like split (no quotes handling beyond basic). Good enough for hooks.
    std::vector<std::string> parts;
    std::string cur;
    bool in_quote = false;
    char q = 0;
    for (size_t i = 0; i < cmd.size(); ++i) {
        char c = cmd[i];
        if (in_quote) {
            if (c == q) { in_quote = false; }
            else cur.push_back(c);
        } else {
            if (c == '"' || c == '\'') { in_quote = true; q = c; }
            else if (c == ' ' || c == '\t') { if (!cur.empty()) { parts.push_back(cur); cur.clear(); } }
            else cur.push_back(c);
        }
    }
    if (!cur.empty()) parts.push_back(cur);
    return parts;
}

texc::ports::ProcessResult BuildProjectService::run_command(const std::string& command_line, const std::string& cwd, std::vector<std::string>& commands_run) {
    commands_run.push_back(command_line);
    auto parts = split_command(command_line);
    texc::ports::ProcessSpec spec;
    if (parts.empty()) {
        return {127, "empty command"};
    }
    spec.program = parts[0];
    for (size_t i = 1; i < parts.size(); ++i) spec.args.push_back(parts[i]);
    spec.working_directory = cwd;
    return runner_.run(spec);
}

texc::ports::ProcessResult BuildProjectService::run_compiler(const texc::domain::ProjectConfig& cfg, const std::string& project_dir, std::vector<std::string>& commands_run) {
    texc::ports::ProcessSpec spec;
    spec.program = cfg.compiler;
    spec.working_directory = project_dir;

    if (cfg.compiler == "latexmk") {
        // latexmk -pdf/-xelatex/-lualatex -output-directory=build main.tex
        spec.args.push_back("-pdf");
        spec.args.push_back("-interaction=nonstopmode");
        spec.args.push_back("-output-directory=" + cfg.build_dir);
        for (const auto& f : cfg.extra_flags) spec.args.push_back(f);
        spec.args.push_back(cfg.main);
    } else {
        spec.args.push_back("-interaction=nonstopmode");
        spec.args.push_back("-halt-on-error");
        spec.args.push_back("-output-directory=" + cfg.build_dir);
        for (const auto& f : cfg.extra_flags) spec.args.push_back(f);
        spec.args.push_back(cfg.main);
    }

    // record command line
    std::string cmdline = spec.program;
    for (const auto& a : spec.args) { cmdline += " "; cmdline += a; }
    commands_run.push_back(cmdline);
    return runner_.run(spec);
}

BuildResult BuildProjectService::build(const BuildRequest& req) {
    BuildResult result;
    if (req.project_dir.empty()) {
        result.message = "Project directory is required";
        return result;
    }

    std::string err;
    auto cfg = load_config(req.project_dir, err);
    if (!err.empty()) {
        result.message = err;
        return result;
    }

    // Ensure build dir exists
    fs_.create_directories(j(req.project_dir, cfg.build_dir));

    // pre-build hooks
    for (const auto& hook : cfg.pre_build) {
        auto r = run_command(hook, req.project_dir, result.commands_run);
        if (r.exit_code != 0) {
            result.message = "Pre-build hook failed: " + hook;
            result.diagnostics.push_back({texc::domain::Severity::Error, "", 0, result.message + "\n" + r.output});
            return result;
        }
    }

    // First compile pass
    auto r1 = run_compiler(cfg, req.project_dir, result.commands_run);
    std::string combined_output = r1.output;
    auto diags1 = texc::domain::LogParser::parse(r1.output);
    result.diagnostics.insert(result.diagnostics.end(), diags1.begin(), diags1.end());
    if (r1.exit_code != 0) {
        result.message = "Compilation failed";
        // keep diagnostics
        return result;
    }

    // latexmk handles its own reruns/tools
    if (cfg.compiler != "latexmk") {
        const std::string base = shell_basename_no_ext(cfg.main);
        const std::string build_dir = j(req.project_dir, cfg.build_dir);

        bool need_biber = texc::domain::LogParser::needs_biber(r1.output);
        bool need_bibtex = texc::domain::LogParser::needs_bibtex(r1.output);

        // Also detect bcf/aux presence as hint
        if (!need_biber && !need_bibtex) {
            if (fs_.exists(j(build_dir, base + ".bcf"))) {
                // if biber is expected by biblatex, a bcf existing is a strong hint; but only run if log indicates? 
                // keep conservative: only if biber/bibtex indicated by log
            }
        }

        if (need_biber) {
            texc::ports::ProcessSpec biber;
            biber.program = "biber";
            biber.args = {"--input-directory", build_dir, "--output-directory", build_dir, base};
            biber.working_directory = req.project_dir;
            std::string cmdline = "biber --input-directory " + build_dir + " --output-directory " + build_dir + " " + base;
            result.commands_run.push_back(cmdline);
            auto rb = runner_.run(biber);
            combined_output += "\n" + rb.output;
            if (rb.exit_code != 0) {
                result.diagnostics.push_back({texc::domain::Severity::Error, "", 0, "biber failed"});
                result.message = "biber failed";
                return result;
            }
        } else if (need_bibtex) {
            texc::ports::ProcessSpec bibtex;
            bibtex.program = "bibtex";
            bibtex.args = {j(cfg.build_dir, base)};
            bibtex.working_directory = req.project_dir;
            std::string cmdline = "bibtex " + j(cfg.build_dir, base);
            result.commands_run.push_back(cmdline);
            auto rb = runner_.run(bibtex);
            combined_output += "\n" + rb.output;
            if (rb.exit_code != 0) {
                result.diagnostics.push_back({texc::domain::Severity::Error, "", 0, "bibtex failed"});
                result.message = "bibtex failed";
                return result;
            }
        }

        bool rerun = texc::domain::LogParser::needs_rerun(r1.output) || need_biber || need_bibtex;
        int extra_passes = 0;
        while (rerun && extra_passes < 3) {
            auto rN = run_compiler(cfg, req.project_dir, result.commands_run);
            combined_output += "\n" + rN.output;
            auto diagsN = texc::domain::LogParser::parse(rN.output);
            // replace diagnostics with latest pass diagnostics for clarity
            result.diagnostics = diagsN;
            if (rN.exit_code != 0) {
                result.message = "Compilation failed";
                return result;
            }
            ++extra_passes;
            rerun = texc::domain::LogParser::needs_rerun(rN.output) && extra_passes < 3;
        }
    }

    // post-build hooks
    for (const auto& hook : cfg.post_build) {
        auto r = run_command(hook, req.project_dir, result.commands_run);
        if (r.exit_code != 0) {
            result.message = "Post-build hook failed: " + hook;
            result.diagnostics.push_back({texc::domain::Severity::Error, "", 0, result.message + "\n" + r.output});
            return result;
        }
    }

    result.ok = true;
    result.message = "Build succeeded";
    if (result.diagnostics.empty()) {
        // keep any warnings parsed from the final state? we already stored; if latexmk path, diags1 stored
    }
    // ensure diagnostics reflect final compile output when no rerun path replaced them
    if (cfg.compiler == "latexmk") {
        result.diagnostics = texc::domain::LogParser::parse(combined_output);
    }
    return result;
}

} // namespace texc::app
