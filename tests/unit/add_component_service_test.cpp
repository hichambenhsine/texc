#include "texc/app/add_component.hpp"
#include "fakes/in_memory_fs.hpp"
#include <gtest/gtest.h>

namespace texc::app {

static void make_project(texc::test::InMemoryFileSystem& fs) {
    fs.create_directories("/p/sections");
    fs.create_directories("/p/chapters");
    fs.create_directories("/p/assets");
    fs.write_text("/p/main.tex", "\\documentclass{article}\n\\begin{document}\nHello\n\\end{document}\n");
}

TEST(AddComponentService, AddsSectionAndChapterIdempotently) {
    texc::test::InMemoryFileSystem fs;
    make_project(fs);
    AddComponentService svc(fs);

    auto r1 = svc.add_section("/p", "intro");
    ASSERT_TRUE(r1.ok) << r1.message;
    auto r2 = svc.add_section("/p", "intro");
    ASSERT_TRUE(r2.ok) << r2.message;

    std::string main;
    ASSERT_TRUE(fs.read_text("/p/main.tex", main));
    EXPECT_EQ(std::count(main.begin(), main.end(), 'i') > 0, true); // sanity
    // ensure only one include
    size_t count = 0;
    std::string needle = "\\input{sections/intro.tex}";
    for (size_t pos = 0; (pos = main.find(needle, pos)) != std::string::npos; pos += needle.size()) ++count;
    EXPECT_EQ(count, 1u);

    auto c = svc.add_chapter("/p", "one");
    ASSERT_TRUE(c.ok) << c.message;
    ASSERT_TRUE(fs.read_text("/p/main.tex", main));
    EXPECT_NE(main.find("\\include{chapters/one}"), std::string::npos);
}

TEST(AddComponentService, AddsBibPackageAndFigure) {
    texc::test::InMemoryFileSystem fs;
    make_project(fs);
    fs.write_text("/tmp/plot.png", "PNGDATA");
    AddComponentService svc(fs);

    auto bib = svc.add_bib("/p");
    ASSERT_TRUE(bib.ok) << bib.message;
    std::string main;
    ASSERT_TRUE(fs.read_text("/p/main.tex", main));
    EXPECT_NE(main.find("\\usepackage[backend=biber]{biblatex}"), std::string::npos);
    EXPECT_NE(main.find("\\addbibresource{references.bib}"), std::string::npos);
    EXPECT_NE(main.find("\\printbibliography"), std::string::npos);
    EXPECT_TRUE(fs.exists("/p/references.bib"));

    auto pkg = svc.add_package("/p", "amsmath");
    ASSERT_TRUE(pkg.ok) << pkg.message;
    ASSERT_TRUE(fs.read_text("/p/main.tex", main));
    EXPECT_NE(main.find("\\usepackage{amsmath}"), std::string::npos);

    auto fig = svc.add_figure("/p", "/tmp/plot.png");
    ASSERT_TRUE(fig.ok) << fig.message;
    EXPECT_TRUE(fs.exists("/p/assets/plot.png"));
    EXPECT_NE(fig.message.find("\\includegraphics"), std::string::npos);
}

} // namespace texc::app
