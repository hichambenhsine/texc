#include "adapters/inbound/cli/commands/remove_rename_command.hpp"
#include "fakes/in_memory_fs.hpp"
#include <gtest/gtest.h>
#include <sstream>
#include <iostream>

namespace texc::cli {

TEST(RemoveRenameCommands, RemoveAndRenameSection) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/workspace/sections");
    fs.write_text("/workspace/texc.toml", "name=\"p\"\nmain=\"main.tex\"\ncompiler=\"pdflatex\"\nbuild_dir=\"build\"\ndoc_class=\"article\"\n");
    fs.write_text("/workspace/main.tex", "\\documentclass{article}\n\\begin{document}\n\\input{sections/intro.tex}\n\\end{document}\n");
    fs.write_text("/workspace/sections/intro.tex", "hi\n");

    texc::app::RemoveComponentService rm(fs);
    texc::app::RenameComponentService rn(fs);
    RenameCommand renameCmd(rn, fs);
    RemoveCommand removeCmd(rm, fs);

    std::ostringstream cap; auto* old = std::cout.rdbuf(cap.rdbuf());
    int code = renameCmd.execute({"section", "intro", "background"});
    std::cout.rdbuf(old);
    EXPECT_EQ(code, 0);
    EXPECT_TRUE(fs.exists("/workspace/sections/background.tex"));

    cap.str(""); cap.clear(); old = std::cout.rdbuf(cap.rdbuf());
    code = removeCmd.execute({"section", "background"});
    std::cout.rdbuf(old);
    EXPECT_EQ(code, 0);
    EXPECT_FALSE(fs.exists("/workspace/sections/background.tex"));
}

} // namespace texc::cli
