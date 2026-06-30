#include "texc/app/open_service.hpp"

namespace texc::app {

static std::string j(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/' || a.back() == '\\') return a + "/" + b;
    return a + "/" + b;
}

static std::string base_no_ext(const std::string& name) {
    auto slash = name.find_last_of("/\\");
    std::string base = (slash == std::string::npos) ? name : name.substr(slash + 1);
    auto dot = base.rfind('.');
    if (dot == std::string::npos) return base;
    return base.substr(0, dot);
}

OpenPdfService::OpenPdfService(texc::ports::IFileSystem& fs, texc::ports::IProcessRunner& runner)
    : fs_(fs), runner_(runner) {}

OpenResult OpenPdfService::open(const std::string& project_dir, const std::string& main_tex, const std::string& build_dir) const {
    if (project_dir.empty()) return {false, "Project directory is required"};
    const std::string pdf = j(j(project_dir, build_dir), base_no_ext(main_tex) + ".pdf");
    if (!fs_.exists(pdf)) return {false, "PDF not found: " + pdf};

    texc::ports::ProcessSpec spec;
#if defined(_WIN32)
    spec.program = "cmd";
    spec.args = {"/C", "start", "", pdf};
#elif defined(__APPLE__)
    spec.program = "open";
    spec.args = {pdf};
#else
    spec.program = "xdg-open";
    spec.args = {pdf};
#endif
    spec.working_directory = project_dir;
    auto r = runner_.run(spec);
    if (r.exit_code != 0) return {false, "Failed to open PDF: " + r.output};
    return {true, "Opened " + pdf};
}

} // namespace texc::app
