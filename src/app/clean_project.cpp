#include "texc/app/clean_project.hpp"
#include <algorithm>

namespace texc::app {

static std::string j(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/' || a.back() == '\\') return a + "/" + b;
    return a + "/" + b;
}

static bool has_ext(const std::string& name, const std::string& ext) {
    if (name.size() < ext.size()) return false;
    return name.compare(name.size() - ext.size(), ext.size(), ext) == 0;
}

CleanProjectService::CleanProjectService(texc::ports::IFileSystem& fs) : fs_(fs) {}

CleanResult CleanProjectService::clean(const CleanRequest& req) {
    CleanResult res;
    if (req.project_dir.empty()) {
        res.message = "Project directory is required";
        return res;
    }

    const std::vector<std::string> aux_exts = {
        ".aux", ".log", ".toc", ".out", ".fls", ".fdb_latexmk", ".bbl", ".blg",
        ".bcf", ".run.xml", ".nav", ".snm", ".vrb", ".lof", ".lot", ".synctex.gz"
    };

    auto clean_dir = [&](const std::string& dir) {
        if (!fs_.exists(dir) || !fs_.is_directory(dir)) return;
        auto nodes = fs_.list_directory(dir);
        for (const auto& n : nodes) {
            if (n.is_directory) continue;
            bool remove = false;
            for (const auto& ext : aux_exts) {
                if (has_ext(n.name, ext)) { remove = true; break; }
            }
            if (!remove && req.all && has_ext(n.name, ".pdf")) remove = true;
            if (remove) {
                const std::string path = j(dir, n.name);
                if (fs_.remove_file(path)) res.removed.push_back(path);
            }
        }
    };

    clean_dir(req.project_dir);
    clean_dir(j(req.project_dir, req.build_dir));

    res.ok = true;
    res.message = "Cleaned " + std::to_string(res.removed.size()) + " file(s)";
    return res;
}

} // namespace texc::app
