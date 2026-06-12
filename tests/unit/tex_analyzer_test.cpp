#include "texc/domain/tex_analyzer.hpp"
#include <gtest/gtest.h>

namespace texc::domain {

TEST(TexAnalyzer, InputAndPackageManagement) {
    std::string tex = "\\documentclass{article}\n\\begin{document}\nHello\n\\end{document}\n";
    EXPECT_FALSE(TexAnalyzer::has_input(tex, "sections/intro.tex"));
    auto with_input = TexAnalyzer::ensure_input(tex, "sections/intro.tex");
    EXPECT_TRUE(TexAnalyzer::has_input(with_input, "sections/intro.tex"));
    EXPECT_EQ(TexAnalyzer::ensure_input(with_input, "sections/intro.tex"), with_input);

    auto renamed = TexAnalyzer::rename_input(with_input, "sections/intro.tex", "sections/methods.tex");
    EXPECT_TRUE(TexAnalyzer::has_input(renamed, "sections/methods.tex"));
    EXPECT_FALSE(TexAnalyzer::has_input(renamed, "sections/intro.tex"));

    auto removed = TexAnalyzer::remove_input(renamed, "sections/methods.tex");
    EXPECT_FALSE(TexAnalyzer::has_input(removed, "sections/methods.tex"));

    EXPECT_FALSE(TexAnalyzer::has_package(tex, "graphicx"));
    auto with_pkg = TexAnalyzer::ensure_package(tex, "graphicx");
    EXPECT_TRUE(TexAnalyzer::has_package(with_pkg, "graphicx"));
    EXPECT_EQ(TexAnalyzer::ensure_package(with_pkg, "graphicx"), with_pkg);
}

TEST(TexAnalyzer, BiblatexInjectionIsIdempotent) {
    std::string tex = "\\documentclass{article}\n\\begin{document}\nHi\n\\end{document}\n";
    auto b1 = TexAnalyzer::ensure_biblatex(tex, "references.bib");
    EXPECT_NE(b1.find("\\usepackage[backend=biber]{biblatex}"), std::string::npos);
    EXPECT_NE(b1.find("\\addbibresource{references.bib}"), std::string::npos);
    EXPECT_NE(b1.find("\\printbibliography"), std::string::npos);
    auto b2 = TexAnalyzer::ensure_biblatex(b1, "references.bib");
    EXPECT_EQ(b2, b1);
}

TEST(TexAnalyzer, StatsAndCounts) {
    std::string tex = "% comment line\n\\documentclass{article}\n\\begin{document}\n"
                      "\\section{Intro}\nThis is four words.\n"
                      "\\chapter{One}\nTODO fix this FIXME later.\n"
                      "\\end{document}\n";
    EXPECT_EQ(TexAnalyzer::count_sections(tex), 1u);
    EXPECT_EQ(TexAnalyzer::count_chapters(tex), 1u);
    EXPECT_EQ(TexAnalyzer::count_todos(tex), 2u);
    auto words = TexAnalyzer::count_words(tex);
    EXPECT_GE(words, 6u);
    EXPECT_LE(words, 20u);
    EXPECT_EQ(TexAnalyzer::extract_document_class(tex), "article");
}

} // namespace texc::domain
