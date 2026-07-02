#include "cli_app.hpp"
#include <algorithm>
#include <sstream>

#if defined(_WIN32)
  #include <stdlib.h>
#endif

namespace texc::cli {

static std::string get_env_path() {
#if defined(_WIN32)
    char* buf = nullptr;
    size_t len = 0;
    if (_dupenv_s(&buf, &len, "PATH") == 0 && buf != nullptr) {
        std::string v(buf);
        free(buf);
        return v;
    }
    return {};
#else
    const char* p = std::getenv("PATH");
    return p ? std::string(p) : std::string();
#endif
}

static std::vector<std::string> split_path(const std::string& path) {
    std::vector<std::string> out;
    std::string cur;
#if defined(_WIN32)
    const char sep = ';';
#else
    const char sep = ':';
#endif
    for (char c : path) {
        if (c == sep) { if (!cur.empty()) out.push_back(cur); cur.clear(); }
        else cur.push_back(c);
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

static std::string joinp(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/' || a.back() == '\\') return a + b;
    return a + "/" + b;
}

CliApp::CliApp(CommandRegistry& registry,
               texc::ports::IConsole& console,
               texc::ports::IProcessRunner& runner,
               texc::ports::IFileSystem& fs,
               std::string plugins_dir,
               std::string path_env)
    : registry_(registry), console_(console), runner_(runner), fs_(fs), plugins_dir_(std::move(plugins_dir)), path_env_(std::move(path_env)) {}

std::string CliApp::version() const {
    return "texc 1.0.0";
}

std::string CliApp::help_text() const {
    std::ostringstream os;
    os << version() << "\n\n";
    os << "Usage:\n  texc <command> [options]\n\n";
    os << "Commands:\n";
    for (auto* cmd : registry_.all()) {
        os << "  " << cmd->name();
        // pad
        std::string n = cmd->name();
        for (size_t i = n.size(); i < 14; ++i) os << ' ';
        os << cmd->summary() << "\n";
    }
    os << "\nGlobal options:\n";
    os << "  --help       Show this help\n";
    os << "  --version    Show version\n";
    return os.str();
}

int CliApp::try_external(const std::string& name, const std::vector<std::string>& args) {
    const std::string exe = "texc-" + name;
    std::vector<std::string> candidates;

    if (!plugins_dir_.empty()) {
        candidates.push_back(joinp(plugins_dir_, exe));
#if defined(_WIN32)
        candidates.push_back(joinp(plugins_dir_, exe + ".exe"));
#endif
    }

    std::string path = path_env_.empty() ? get_env_path() : path_env_;
    for (const auto& dir : split_path(path)) {
        candidates.push_back(joinp(dir, exe));
#if defined(_WIN32)
        candidates.push_back(joinp(dir, exe + ".exe"));
#endif
    }

    for (const auto& c : candidates) {
        if (!fs_.exists(c)) continue;
        texc::ports::ProcessSpec spec;
        spec.program = c;
        spec.args = args;
        spec.working_directory = fs_.current_path();
        auto r = runner_.run(spec);
        if (!r.output.empty()) console_.write_out(r.output);
        return r.exit_code;
    }
    return 127;
}

int CliApp::run(const std::vector<std::string>& argv) {
    // argv includes program name as first element if passed like main()
    std::vector<std::string> args = argv;
    if (!args.empty()) {
        // drop argv[0]
        args.erase(args.begin());
    }

    if (args.empty()) {
        console_.write_out(help_text());
        return 0;
    }

    const std::string cmd = args[0];
    if (cmd == "--help" || cmd == "-h" || cmd == "help") {
        console_.write_out(help_text());
        return 0;
    }
    if (cmd == "--version" || cmd == "-V" || cmd == "version") {
        console_.write_out(version() + "\n");
        return 0;
    }

    std::vector<std::string> subargs(args.begin() + 1, args.end());
    if (auto* c = registry_.find(cmd)) {
        return c->execute(subargs);
    }

    int ext = try_external(cmd, subargs);
    if (ext != 127) return ext;

    console_.write_err("Unknown command: " + cmd + "\n\n");
    console_.write_err(help_text());
    return 1;
}

} // namespace texc::cli
