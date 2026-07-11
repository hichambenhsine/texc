#include "adapters/inbound/cli/cli_app.hpp"
#include "adapters/inbound/cli/commands/add_command.hpp"
#include "adapters/inbound/cli/commands/build_clean_command.hpp"
#include "adapters/inbound/cli/commands/init_command.hpp"
#include "adapters/inbound/cli/commands/new_command.hpp"
#include "adapters/inbound/cli/commands/open_command.hpp"
#include "adapters/inbound/cli/commands/remove_rename_command.hpp"
#include "adapters/inbound/cli/commands/utility_commands.hpp"
#include "adapters/inbound/cli/commands/watch_command.hpp"
#include "texc/adapters/outbound/disk_template_source.hpp"
#include "texc/adapters/outbound/local_fs.hpp"
#include "texc/adapters/outbound/subprocess_runner.hpp"
#include "texc/adapters/outbound/terminal_console.hpp"
#include "texc/app/add_component.hpp"
#include "texc/app/build_project.hpp"
#include "texc/app/clean_project.hpp"
#include "texc/app/create_project.hpp"
#include "texc/app/doctor_service.hpp"
#include "texc/app/init_project.hpp"
#include "texc/app/manage_component.hpp"
#include "texc/app/open_service.hpp"
#include "texc/app/stats_service.hpp"
#include "texc/domain/project.hpp"
#include "texc/domain/toml_parser.hpp"

#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace {

std::string home_dir() {
#ifdef _WIN32
    const char* h = std::getenv("USERPROFILE");
#else
    const char* h = std::getenv("HOME");
#endif
    return h ? std::string(h) : std::string();
}

std::string join_path(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/' || a.back() == '\\') return a + b;
    return a + "/" + b;
}

struct GlobalConfig {
    std::string author;
    std::string compiler = "pdflatex";
    std::string doc_class = "article";
    std::string editor;
};

GlobalConfig load_global_config(texc::ports::IFileSystem& fs) {
    GlobalConfig cfg;
    const std::string home = home_dir();
    if (home.empty()) return cfg;
    const std::string path = join_path(join_path(join_path(home, ".config"), "texc"), "config.toml");
    std::string text;
    if (!fs.read_text(path, text)) return cfg;
    try {
        auto t = texc::domain::TomlParser::parse(text);
        if (t.count("author") && t["author"].is_string()) cfg.author = t["author"].as_string();
        if (t.count("compiler") && t["compiler"].is_string()) cfg.compiler = t["compiler"].as_string();
        if (t.count("doc_class") && t["doc_class"].is_string()) cfg.doc_class = t["doc_class"].as_string();
        if (t.count("editor") && t["editor"].is_string()) cfg.editor = t["editor"].as_string();
    } catch (...) {
    }
    return cfg;
}

} // namespace

int main(int argc, char** argv) {
    texc::adapters::LocalFileSystem fs;
    texc::adapters::SubprocessRunner runner;
    texc::adapters::TerminalConsole console;

    const std::string home = home_dir();
    const std::string config_dir = home.empty() ? std::string() : join_path(join_path(home, ".config"), "texc");
    const std::string templates_dir = config_dir.empty() ? std::string() : join_path(config_dir, "templates");
    const std::string plugins_dir = config_dir.empty() ? std::string() : join_path(config_dir, "plugins");

    auto global = load_global_config(fs);
    texc::adapters::DiskTemplateSource template_source(fs, templates_dir);

    texc::app::CreateProjectService create_svc(fs, template_source, console);
    texc::app::InitProjectService init_svc(fs);
    texc::app::AddComponentService add_svc(fs);
    texc::app::RemoveComponentService remove_svc(fs);
    texc::app::RenameComponentService rename_svc(fs);
    texc::app::BuildProjectService build_svc(fs, runner);
    texc::app::CleanProjectService clean_svc(fs);
    texc::app::OpenPdfService open_svc(fs, runner);
    texc::app::DoctorService doctor_svc(runner);
    texc::app::StatsService stats_svc(fs);

    texc::cli::NewCommandDefaults new_defaults;
    new_defaults.author = global.author;
    new_defaults.compiler = global.compiler;
    new_defaults.doc_class = global.doc_class;

    texc::cli::CommandRegistry registry;
    registry.register_command(std::make_unique<texc::cli::NewCommand>(create_svc, fs, new_defaults));
    registry.register_command(std::make_unique<texc::cli::InitCommand>(init_svc, fs));
    registry.register_command(std::make_unique<texc::cli::AddCommand>(add_svc, fs));
    registry.register_command(std::make_unique<texc::cli::RemoveCommand>(remove_svc, fs));
    registry.register_command(std::make_unique<texc::cli::RenameCommand>(rename_svc, fs));
    registry.register_command(std::make_unique<texc::cli::BuildCommand>(build_svc, fs, console));
    registry.register_command(std::make_unique<texc::cli::CleanCommand>(clean_svc, fs));
    registry.register_command(std::make_unique<texc::cli::WatchCommand>(build_svc, fs, console));
    registry.register_command(std::make_unique<texc::cli::OpenCommand>(open_svc, fs));
    registry.register_command(std::make_unique<texc::cli::TemplatesCommand>(template_source));
    registry.register_command(std::make_unique<texc::cli::DoctorCommand>(doctor_svc, console));
    registry.register_command(std::make_unique<texc::cli::StatsCommand>(stats_svc, fs));
    registry.register_command(std::make_unique<texc::cli::CompletionsCommand>());

    const char* path_env_c = std::getenv("PATH");
    std::string path_env = path_env_c ? std::string(path_env_c) : std::string();
    texc::cli::CliApp app(registry, console, runner, fs, plugins_dir, path_env);

    std::vector<std::string> args;
    for (int i = 0; i < argc; ++i) args.emplace_back(argv[i]);
    return app.run(args);
}
