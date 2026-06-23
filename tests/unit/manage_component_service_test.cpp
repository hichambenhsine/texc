#include "texc/app/manage_component.hpp"
#include "fakes/in_memory_fs.hpp"
#include <gtest/gtest.h>

namespace texc::app {

TEST(ManageComponentService, RemoveAndRenameSection) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/p/sections");
    fs.write_text("/p/sections/intro.tex", "\\section{Intro}\n");
    fs.write_text("/p/main.tex", "\\documentclass{article}\n\\begin{document}\n\\input{sections/intro.tex}\n\\end{document}\n");

    RenameComponentService ren(fs);
    auto rr = ren.rename_section("/p", "intro", "background");
    ASSERT_TRUE(rr.ok) << rr.message;
    EXPECT_FALSE(fs.exists("/p/sections/intro.tex"));
    EXPECT_TRUE(fs.exists("/p/sections/background.tex"));
    std::string main;
    ASSERT_TRUE(fs.read_text("/p/main.tex", main));
    EXPECT_NE(main.find("\\input{sections/background.tex}"), std::string::npos);
    EXPECT_EQ(main.find("\\input{sections/intro.tex}"), std::string::npos);

    RemoveComponentService rem(fs);
    auto rm = rem.remove_section("/p", "background");
    ASSERT_TRUE(rm.ok) << rm.message;
    EXPECT_FALSE(fs.exists("/p/sections/background.tex"));
    ASSERT_TRUE(fs.read_text("/p/main.tex", main));
    EXPECT_EQ(main.find("background"), std::string::npos);
}

TEST(ManageComponentService, RenameChapterUpdatesInclude) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/p/chapters");
    fs.write_text("/p/chapters/one.tex", "\\chapter{One}\n");
    fs.write_text("/p/main.tex", "\\documentclass{book}\n\\begin{document}\n\\include{chapters/one}\n\\end{document}\n");

    RenameComponentService ren(fs);
    auto rr = ren.rename_chapter("/p", "one", "intro");
    ASSERT_TRUE(rr.ok) << rr.message;
    std::string main;
    ASSERT_TRUE(fs.read_text("/p/main.tex", main));
    EXPECT_NE(main.find("\\include{chapters/intro}"), std::string::npos);
    EXPECT_EQ(main.find("\\include{chapters/one}"), std::string::npos);
}

} // namespace texc::app
