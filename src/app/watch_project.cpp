#include "texc/app/watch_project.hpp"
#include <chrono>
#include <thread>

namespace texc::app {

static std::string j(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/' || a.back() == '\\') return a + "/" + b;
    return a + "/" + b;
}

static bool ends_with(const std::string& s, const std::string& suf) {
    if (s.size() < suf.size()) return false;
    return s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

WatchProjectService::WatchProjectService(texc::ports::IFileSystem& fs, BuildProjectService& builder)
    : fs_(fs), builder_(builder) {}

std::map<std::string, std::int64_t> WatchProjectService::snapshot(const std::string& project_dir) const {
    std::map<std::string, std::int64_t> snap;
    // scan project_dir recursively-ish (one level + sections/chapters) for .tex/.bib
    auto scan_dir = [&](const std::string& dir, auto&& self) -> void {
        if (!fs_.exists(dir) || !fs_.is_directory(dir)) return;
        auto nodes = fs_.list_directory(dir);
        for (const auto& n : nodes) {
            const std::string path = j(dir, n.name);
            if (n.is_directory) {
                // skip build dir name? keep simple and scan; build dir usually has aux not tex/bib
                if (n.name == "build" || n.name == ".git") continue;
                self(path, self);
            } else {
                if (ends_with(n.name, ".tex") || ends_with(n.name, ".bib")) {
                    snap[path] = fs_.last_write_time_epoch_seconds(path);
                }
            }
        }
    };
    scan_dir(project_dir, scan_dir);
    return snap;
}

WatchResult WatchProjectService::watch(const WatchRequest& req) {
    WatchResult res;
    if (req.project_dir.empty()) {
        res.message = "Project directory is required";
        return res;
    }
    if (!fs_.exists(req.project_dir)) {
        res.message = "Project directory does not exist";
        return res;
    }

    auto prev = snapshot(req.project_dir);
    int iterations = 0;
    while (req.max_iterations < 0 || iterations < req.max_iterations) {
        if (req.sleep_fn) req.sleep_fn(req.sleep_ms);
        else if (req.sleep_ms > 0) std::this_thread::sleep_for(std::chrono::milliseconds(req.sleep_ms));

        auto cur = snapshot(req.project_dir);
        bool changed = (cur.size() != prev.size());
        if (!changed) {
            for (const auto& [k, v] : cur) {
                auto it = prev.find(k);
                if (it == prev.end() || it->second != v) { changed = true; break; }
            }
        }
        if (changed) {
            builder_.build({req.project_dir});
            ++res.builds_triggered;
            prev = cur;
        }

        ++iterations;
        if (req.max_iterations < 0) {
            // infinite mode; but avoid tight loop
            if (!req.sleep_fn && req.sleep_ms <= 0) std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }
    }

    res.ok = true;
    res.message = "Watch finished";
    return res;
}

} // namespace texc::app
