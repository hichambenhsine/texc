#include "texc/domain/log_parser.hpp"
#include <gtest/gtest.h>

namespace texc::domain {

TEST(LogParser, ParsesFileLineErrorsAndWarnings) {
    std::string log = "./main.tex:12: Undefined control sequence.\n"
                      "LaTeX Warning: Reference `sec:intro' on input line 42.\n"
                      "Package hyperref Warning: Token not allowed in a PDF string on input line 7.\n"
                      "Overfull \\hbox (12.0pt too wide) in paragraph at lines 10--12\n";
    auto diags = LogParser::parse(log);
    ASSERT_GE(diags.size(), 4u);
    EXPECT_EQ(diags[0].severity, Severity::Error);
    EXPECT_EQ(diags[0].file, "./main.tex");
    EXPECT_EQ(diags[0].line, 12);

    bool found_ref_warning = false;
    bool found_hbox = false;
    for (const auto& d : diags) {
        if (d.severity == Severity::Warning && d.line == 42 && d.message.find("Reference") != std::string::npos) found_ref_warning = true;
        if (d.severity == Severity::Warning && d.message.find("Overfull") != std::string::npos) found_hbox = true;
    }
    EXPECT_TRUE(found_ref_warning);
    EXPECT_TRUE(found_hbox);
}

TEST(LogParser, ParsesBangErrors) {
    std::string log = "! LaTeX Error: Missing \\begin{document}.\nl.5 \\section{Hi}\n";
    auto diags = LogParser::parse(log);
    ASSERT_FALSE(diags.empty());
    EXPECT_EQ(diags[0].severity, Severity::Error);
    EXPECT_NE(diags[0].message.find("Missing"), std::string::npos);
    EXPECT_EQ(diags[0].line, 5);
}

TEST(LogParser, DetectsRerunAndBiberBibtex) {
    std::string rerun = "LaTeX Warning: Label(s) may have changed. Rerun to get cross-references right.";
    EXPECT_TRUE(LogParser::needs_rerun(rerun));
    EXPECT_FALSE(LogParser::needs_biber(rerun));

    std::string biber = "Package biblatex Warning: Please (re)run Biber on the file: main";
    EXPECT_TRUE(LogParser::needs_biber(biber));
    EXPECT_FALSE(LogParser::needs_bibtex(biber));

    std::string bibtex = "No file main.bbl. Please (re)run BibTeX.";
    EXPECT_TRUE(LogParser::needs_bibtex(bibtex));
    EXPECT_FALSE(LogParser::needs_biber(bibtex));
}

} // namespace texc::domain
