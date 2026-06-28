#include "texc/app/doctor_service.hpp"
#include <algorithm>
#include <sstream>

namespace texc::app {

DoctorService::DoctorService(texc::ports::IProcessRunner& runner) : runner_(runner) {}

static std::string first_line(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '\n' || c == '\r') break;
        out.push_back(c);
    }
    // trim
    while (!out.empty() && (out.back() == ' ' || out.back() == '\t')) out.pop_back();
    return out;
}

DoctorResult DoctorService::check() const {
    DoctorResult res;
    const std::vector<std::string> tools = {"pdflatex", "xelatex", "lualatex", "latexmk", "biber", "bibtex"};
    res.ok = true;
    for (const auto& t : tools) {
        texc::ports::ProcessSpec spec;
        spec.program = t;
        spec.args = {"--version"};
        auto r = runner_.run(spec);
        ToolStatus st;
        st.name = t;
        st.found = (r.exit_code == 0);
        st.version = st.found ? first_line(r.output) : "not found";
        if (!st.found) {
            // core compilers missing is noteworthy but doctor reports status; mark overall ok=false only if none? keep ok=true but report.
            // We'll set ok=false if pdflatex missing as a baseline signal.
        }
        res.tools.push_back(std::move(st));
    }
    // overall ok if at least pdflatex is present
    res.ok = false;
    for (const auto& t : res.tools) {
        if (t.name == "pdflatex" && t.found) { res.ok = true; break; }
    }
    return res;
}

} // namespace texc::app
