#include "texc/domain/log_parser.hpp"
#include <cctype>
#include <regex>
#include <sstream>

namespace texc::domain {

static inline std::string trim_copy(const std::string& s) {
    size_t a = 0;
    size_t b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return s.substr(a, b - a);
}

std::vector<Diagnostic> LogParser::parse(const std::string& log_text) {
    std::vector<Diagnostic> out;
    std::istringstream iss(log_text);
    std::string line;

    std::regex file_line_re(R"(^\(?([^:\n]+?\.(?:tex|bib|sty|cls)):(\d+):\s*(.*)$)");
    std::regex warning_line_re(R"(^(?:LaTeX|Package|Class)\s+(?:(\w+)\s+)?Warning:\s*(.*?)(?:\s+on input line\s+(\d+)\.?)?$)", std::regex::icase);
    std::regex latex_error_re(R"(^!\s*(?:LaTeX Error:\s*)?(.*)$)");
    std::regex line_ref_re(R"(^l\.(\d+)\s*(.*)$)");
    std::regex hbox_re(R"(^(Overfull|Underfull) \\[hv]box\b.*?(?:at lines? (\d+)(?:--(\d+))?)?.*$)");

    std::string current_file;

    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::smatch m;

        if (std::regex_match(line, m, file_line_re)) {
            std::string file = m[1].str();
            int ln = std::stoi(m[2].str());
            std::string msg = trim_copy(m[3].str());
            Severity sev = Severity::Error;
            std::string lower = msg;
            for (auto& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (lower.find("warning") != std::string::npos) sev = Severity::Warning;
            out.push_back({sev, file, ln, msg});
            current_file = file;
            continue;
        }

        if (std::regex_match(line, m, latex_error_re)) {
            std::string msg = trim_copy(m[1].str());
            int ln = 0;
            std::streampos pos = iss.tellg();
            std::string next;
            if (std::getline(iss, next)) {
                if (!next.empty() && next.back() == '\r') next.pop_back();
                std::smatch m2;
                if (std::regex_match(next, m2, line_ref_re)) {
                    ln = std::stoi(m2[1].str());
                    if (msg.empty()) msg = trim_copy(m2[2].str());
                } else {
                    if (pos != std::streampos(-1)) iss.seekg(pos);
                }
            }
            if (msg.empty()) msg = "LaTeX error";
            out.push_back({Severity::Error, current_file, ln, msg});
            continue;
        }

        if (std::regex_search(line, m, warning_line_re)) {
            Diagnostic d;
            d.severity = Severity::Warning;
            d.file = m[1].matched ? m[1].str() : current_file;
            d.message = trim_copy(m[2].str());
            if (m[3].matched) d.line = std::stoi(m[3].str());
            if (d.message.empty()) d.message = "Warning";
            out.push_back(std::move(d));
            continue;
        }

        if (std::regex_match(line, m, hbox_re)) {
            Diagnostic d;
            d.severity = Severity::Warning;
            d.file = current_file;
            d.message = trim_copy(line);
            if (m[2].matched) d.line = std::stoi(m[2].str());
            out.push_back(std::move(d));
        }
    }
    return out;
}

bool LogParser::needs_rerun(const std::string& log_text) {
    return (log_text.find("Rerun to get cross-references right") != std::string::npos) ||
           (log_text.find("Rerun to get citations correct") != std::string::npos) ||
           (log_text.find("Rerun to get outlines right") != std::string::npos) ||
           (log_text.find("Label(s) may have changed") != std::string::npos) ||
           (log_text.find("Please rerun LaTeX") != std::string::npos);
}

bool LogParser::needs_biber(const std::string& log_text) {
    const bool explicit_biber = log_text.find("Please (re)run Biber") != std::string::npos;
    const bool biblatex_no_bbl = (log_text.find("No file ") != std::string::npos) &&
                                 (log_text.find(".bbl") != std::string::npos) &&
                                 (log_text.find("biblatex") != std::string::npos);
    return explicit_biber || biblatex_no_bbl;
}

bool LogParser::needs_bibtex(const std::string& log_text) {
    const bool explicit_bibtex = log_text.find("Please (re)run BibTeX") != std::string::npos;
    const bool no_bbl_no_biblatex = (log_text.find("No file ") != std::string::npos) &&
                                    (log_text.find(".bbl") != std::string::npos) &&
                                    (log_text.find("biblatex") == std::string::npos);
    return explicit_bibtex || no_bbl_no_biblatex;
}

} // namespace texc::domain
