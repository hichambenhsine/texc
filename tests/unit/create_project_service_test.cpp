#include "texc/app/create_project.hpp"
#include "fakes/in_memory_fs.hpp"
#include "fakes/fake_console.hpp"
#include "fakes/fake_template_source.hpp"
#include <gtest/gtest.h>

namespace texc::app {

static texc::test::FakeTemplateSource make_templates() {
    texc::test::FakeTemplateSource src;
    src.add("article", "\\documentclass{{{CLASS}}}\n\\title{{{TITLE}}}\n\\author{{{AUTHOR}}}\n\\date{{{DATE}}}\n\\begin{document}\nHello {{PROJECT_NAME}}\n\\end{document}\n");
    src.add("report", "\\documentclass{{{CLASS}}}\n\\title{{{TITLE}}}\n\\begin{document}\nReport\n\\end{document}\n");
    return src;
}

TEST(CreateProjectService, CreatesScaffold) {
    texc::test::InMemoryFileSystem fs;
    auto templates = make_templates();
    texc::test::FakeConsole console;
    CreateProjectService svc(fs, templates, console);

    CreateProjectRequest req;
    req.name = "paper";
    req.root_dir = "/workspace";
    req.author = "Alice";
    req.doc_class = texc::domain::DocumentClass::Article;
    req.sections = {"intro", "methods"};
    req.date = "2026-06-15";

    auto res = svc.create(req);
    ASSERT_TRUE(res.ok) << res.message;
    EXPECT_TRUE(fs.exists("/workspace/paper/main.tex"));
    EXPECT_TRUE(fs.exists("/workspace/paper/sections/intro.tex"));
    EXPECT_TRUE(fs.exists("/workspace/paper/sections/methods.tex"));
    EXPECT_TRUE(fs.exists("/workspace/paper/assets"));
    EXPECT_TRUE(fs.exists("/workspace/paper/build"));
    EXPECT_TRUE(fs.exists("/workspace/paper/.gitignore"));
    EXPECT_TRUE(fs.exists("/workspace/paper/texc.toml"));

    std::string main;
    ASSERT_TRUE(fs.read_text("/workspace/paper/main.tex", main));
    EXPECT_NE(main.find("\\author{Alice}"), std::string::npos);
    EXPECT_NE(main.find("\\input{sections/intro.tex}"), std::string::npos);
    EXPECT_NE(main.find("\\input{sections/methods.tex}"), std::string::npos);

    std::string toml;
    ASSERT_TRUE(fs.read_text("/workspace/paper/texc.toml", toml));
    EXPECT_NE(toml.find("name = \"paper\""), std::string::npos);
    EXPECT_NE(toml.find("compiler = \"pdflatex\""), std::string::npos);
}

TEST(CreateProjectService, InteractiveModePrompts) {
    texc::test::InMemoryFileSystem fs;
    auto templates = make_templates();
    texc::test::FakeConsole console(true);
    console.push_input("myproj");
    console.push_input("Bob");
    console.push_input("report");
    console.push_input("report");
    CreateProjectService svc(fs, templates, console);

    CreateProjectRequest req;
    req.root_dir = "/workspace";
    req.interactive = true;
    auto res = svc.create(req);
    ASSERT_TRUE(res.ok) << res.message;
    std::string main;
    ASSERT_TRUE(fs.read_text("/workspace/myproj/main.tex", main));
    EXPECT_NE(main.find("Report"), std::string::npos);
}

TEST(CreateProjectService, FailsOnExistingDir) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/workspace/paper");
    auto templates = make_templates();
    texc::test::FakeConsole console;
    CreateProjectService svc(fs, templates, console);
    CreateProjectRequest req;
    req.name = "paper";
    req.root_dir = "/workspace";
    auto res = svc.create(req);
    EXPECT_FALSE(res.ok);
}

} // namespace texc::app
