#pragma once
#include "adapters/inbound/cli/command.hpp"
#include "adapters/inbound/cli/cli_util.hpp"
#include "texc/app/build_project.hpp"
#include "texc/ports/file_system.hpp"
#include "texc/ports/console.hpp"
#include <chrono>
#include <iostream>
#include <map>
#include <thread>

namespace texc::cli {

inline std::map<std::string, std::int64_t> texc_watch_snapshot(texc::ports::IFileSystem& fs, const std::string& dir) {
    std::map<std::string, std::int64_t> snap;
    std::vector<std::string> stack;
    stack.push_back(dir);
    while (!stack.empty()) {
        auto cur = stack.back(); stack.pop_back();
        if (!fs.exists(cur) || !fs.is_directory(cur)) continue;
        auto nodes = fs.list_directory(cur);
        for (const auto& n : nodes) {
            auto path = joinp(cur, n.name);
            if (n.is_directory) {
                if (n.name == "build" || n.name == ".git") continue;
                stack.push_back(path);
            } else {
                if (n.name.size() >= 4 && n.name.rfind(".tex") == n.name.size() - 4) snap[path] = fs.last_write_time_epoch_seconds(path);
                if (n.name.size() >= 4 && n.name.rfind(".bib") == n.name.size() - 4) snap[path] = fs.last_write_time_epoch_seconds(path);
            }
        }
    }
    return snap;
}

class WatchCommand final : public ICommand {
public:
    WatchCommand(texc::app::BuildProjectService& build, texc::ports::IFileSystem& fs, texc::ports::IConsole& console)
        : build_(build), fs_(fs), console_(console) {}

    std::string name() const override { return "watch"; }
    std::string summary() const override { return "Watch for changes and rebuild"; }
    std::string usage() const override { return "texc watch [--once] [--interval-ms N]"; }

    int execute(const std::vector<std::string>& args) override {
        bool once = false;
        int interval_ms = 1000;
        for (size_t i = 0; i < args.size(); ++i) {
            if (args[i] == "--once") once = true;
            else if (args[i] == "--interval-ms" && i + 1 < args.size()) { interval_ms = std::stoi(args[++i]); }
            else { std::cerr << "Unknown option: " << args[i] << "\n"; return 2; }
        }
        console_.write_out("Watching " + fs_.current_path() + "\n");
        auto prev = texc_watch_snapshot(fs_, fs_.current_path());
        auto res = build_.build({fs_.current_path()});
        console_.write_out(res.ok ? "Build succeeded.\n" : "Build failed: " + res.message + "\n");
        if (once) return res.ok ? 0 : 1;

        while (true) {
            std::this_thread::sleep_for(std::chrono::milliseconds(interval_ms));
            auto cur = texc_watch_snapshot(fs_, fs_.current_path());
            bool changed = (cur.size() != prev.size());
            if (!changed) {
                for (const auto& [k,v] : cur) { auto it = prev.find(k); if (it==prev.end() || it->second != v) { changed = true; break; } }
            }
            if (changed) {
                console_.write_out("Change detected, rebuilding...\n");
                auto b = build_.build({fs_.current_path()});
                console_.write_out(b.ok ? "Build succeeded.\n" : "Build failed: " + b.message + "\n");
                prev = cur;
            }
        }
    }

private:
    texc::app::BuildProjectService& build_;
    texc::ports::IFileSystem& fs_;
    texc::ports::IConsole& console_;
};

} // namespace texc::cli
