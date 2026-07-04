#include "adapters/inbound/cli/commands/new_command.hpp"
#include "adapters/inbound/cli/commands/init_command.hpp"
#include "fakes/fake_console.hpp"
#include "fakes/fake_template_source.hpp"
#include "fakes/in_memory_fs.hpp"
#include <gtest/gtest.h>
#include <sstream>
#include <iostream>

namespace texc::cli {

TEST(NewInitCommands, NewCreatesProject) {
    texc::test::InMemoryFileSystem fs;
    texc::test::FakeConsole console;
    texc::test::FakeTemplateSource templates;
    templates.add("article", "\\documentclass{{{CLASS}}}\n\\begin{document}{{TITLE}}\\end{document}\n");
    texc::app::CreateProjectService svc(fs, templates, console);
    NewCommand cmd(svc, fs);

    // capture cout/cerr minimally by just running; command prints to std::cout/cerr.
    // Ensure filesystem side effects happened.
    std::streambuf* old = std::cout.rdbuf();
    std::ostringstream cap;
    std::cout.rdbuf(cap.rdbuf());
    int code = cmd.execute({"paper", "--author", "Alice", "--class", "article"});
    std::cout.rdbuf(old);

    EXPECT_EQ(code, 0);
    EXPECT_TRUE(fs.exists("/workspace/paper/main.tex"));
    EXPECT_TRUE(fs.exists("/workspace/paper/texc.toml"));
}

TEST(NewInitCommands, InitCreatesToml) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/workspace");
    fs.write_text("/workspace/main.tex", "\\documentclass{report}\\begin{document}x\\end{document}");
    texc::app::InitProjectService svc(fs);
    InitCommand cmd(svc, fs);

    std::streambuf* old = std::cout.rdbuf();
    std::ostringstream cap;
    std::cout.rdbuf(cap.rdbuf());
    int code = cmd.execute({});
    std::cout.rdbuf(old);

    EXPECT_EQ(code, 0);
    EXPECT_TRUE(fs.exists("/workspace/texc.toml"));
}

} // namespace texc::cli
