#include "adapters/inbound/cli/commands/add_command.hpp"
#include "fakes/in_memory_fs.hpp"
#include <gtest/gtest.h>
#include <sstream>
#include <iostream>

namespace texc::cli {

TEST(AddCommand, AddsSectionAndPackage) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/workspace");
    fs.write_text("/workspace/texc.toml", "name=\"p\"\nmain=\"main.tex\"\ncompiler=\"pdflatex\"\nbuild_dir=\"build\"\ndoc_class=\"article\"\n");
    fs.write_text("/workspace/main.tex", "\\documentclass{article}\n\\begin{document}\nHello\n\\end{document}\n");

    texc::app::AddComponentService svc(fs);
    AddCommand cmd(svc, fs);

    std::ostringstream cap;
    auto* old = std::cout.rdbuf(cap.rdbuf());
    int code = cmd.execute({"section", "intro"});
    std::cout.rdbuf(old);
    EXPECT_EQ(code, 0);
    EXPECT_TRUE(fs.exists("/workspace/sections/intro.tex"));

    cap.str(""); cap.clear();
    old = std::cout.rdbuf(cap.rdbuf());
    code = cmd.execute({"pkg", "amsmath"});
    std::cout.rdbuf(old);
    EXPECT_EQ(code, 0);
    std::string main;
    ASSERT_TRUE(fs.read_text("/workspace/main.tex", main));
    EXPECT_NE(main.find("amsmath"), std::string::npos);
}

} // namespace texc::cli
