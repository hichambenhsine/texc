#include "texc/app/stats_service.hpp"
#include "texc/domain/tex_analyzer.hpp"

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

StatsService::StatsService(texc::ports::IFileSystem& fs) : fs_(fs) {}

StatsResult StatsService::analyze(const std::string& project_dir) const {
    StatsResult res;
    if (project_dir.empty()) { res.message = "Project directory is required"; return res; }
    if (!fs_.exists(project_dir) || !fs_.is_directory(project_dir)) {
        res.message = "Project directory does not exist";
        return res;
    }

    auto scan_dir = [&](const std::string& dir, auto&& self) -> void {
        auto nodes = fs_.list_directory(dir);
        for (const auto& n : nodes) {
            const std::string path = j(dir, n.name);
            if (n.is_directory) {
                if (n.name == "build" || n.name == ".git") continue;
                self(path, self);
            } else if (ends_with(n.name, ".tex")) {
                std::string content;
                if (!fs_.read_text(path, content)) continue;
                ++res.file_count;
                res.word_count += texc::domain::TexAnalyzer::count_words(content);
                res.section_count += texc::domain::TexAnalyzer::count_sections(content);
                res.chapter_count += texc::domain::TexAnalyzer::count_chapters(content);
                res.todo_count += texc::domain::TexAnalyzer::count_todos(content);
            }
        }
    };

    scan_dir(project_dir, scan_dir);
    res.ok = true;
    res.message = "Analysis complete";
    return res;
}

} // namespace texc::app
