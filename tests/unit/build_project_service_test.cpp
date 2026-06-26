#include "texc/app/build_project.hpp"
#include "fakes/in_memory_fs.hpp"
#include "fakes/fake_process_runner.hpp"
#include <gtest/gtest.h>

namespace texc::app {

static void write_project(texc::test::InMemoryFileSystem& fs, const std::string& toml) {
    fs.create_directories("/p/build");
    fs.write_text("/p/texc.toml", toml);
    fs.write_text("/p/main.tex", "\\documentclass{article}\\begin{document}Hi\\end{document}\n");
}

TEST(BuildProjectService, RunsCompilerAndPostHook) {
    texc::test::InMemoryFileSystem fs;
    write_project(fs, "name = \"p\"\ncompiler = \"pdflatex\"\nmain = \"main.tex\"\nbuild_dir = \"build\"\nextra_flags = []\npre_build = []\npost_build = [\"echo done\"]\n");
    texc::test::FakeProcessRunner runner;
    runner.set_handler([&](const texc::ports::ProcessSpec& spec) -> texc::ports::ProcessResult {
        if (spec.program == "pdflatex") return {0, "Output written on main.pdf"};
        if (spec.program == "echo") return {0, "done"};
        return {127, "not found"};
    });

    BuildProjectService svc(fs, runner);
    auto res = svc.build({"/p"});
    ASSERT_TRUE(res.ok) << res.message;
    EXPECT_TRUE(runner.called("pdflatex"));
    EXPECT_TRUE(runner.called("echo"));
}

TEST(BuildProjectService, RunsBiberAndRerunWhenNeeded) {
    texc::test::InMemoryFileSystem fs;
    write_project(fs, "name = \"p\"\ncompiler = \"pdflatex\"\nmain = \"main.tex\"\nbuild_dir = \"build\"\nextra_flags = []\npre_build = []\npost_build = []\n");
    texc::test::FakeProcessRunner runner;
    int pdflatex_calls = 0;
    runner.set_handler([&](const texc::ports::ProcessSpec& spec) -> texc::ports::ProcessResult {
        if (spec.program == "pdflatex") {
            ++pdflatex_calls;
            if (pdflatex_calls == 1) return {0, "Please (re)run Biber on the file: main\nLabel(s) may have changed. Rerun to get cross-references right."};
            return {0, "Output written"};
        }
        if (spec.program == "biber") return {0, "Biber done"};
        return {127, "not found"};
    });

    BuildProjectService svc(fs, runner);
    auto res = svc.build({"/p"});
    ASSERT_TRUE(res.ok) << res.message;
    EXPECT_GE(pdflatex_calls, 2);
    EXPECT_TRUE(runner.called("biber"));
}

TEST(BuildProjectService, PreHookFailureAborts) {
    texc::test::InMemoryFileSystem fs;
    write_project(fs, "name = \"p\"\ncompiler = \"pdflatex\"\nmain = \"main.tex\"\nbuild_dir = \"build\"\nextra_flags = []\npre_build = [\"falsecmd\"]\npost_build = []\n");
    texc::test::FakeProcessRunner runner;
    runner.set_response("falsecmd", {1, "boom"});
    runner.set_response("pdflatex", {0, "ok"});

    BuildProjectService svc(fs, runner);
    auto res = svc.build({"/p"});
    EXPECT_FALSE(res.ok);
    EXPECT_FALSE(runner.called("pdflatex"));
}

TEST(BuildProjectService, ReportsDiagnosticsOnFailure) {
    texc::test::InMemoryFileSystem fs;
    write_project(fs, "name = \"p\"\ncompiler = \"pdflatex\"\nmain = \"main.tex\"\nbuild_dir = \"build\"\nextra_flags = []\npre_build = []\npost_build = []\n");
    texc::test::FakeProcessRunner runner;
    runner.set_response("pdflatex", {1, "./main.tex:3: Undefined control sequence."});

    BuildProjectService svc(fs, runner);
    auto res = svc.build({"/p"});
    EXPECT_FALSE(res.ok);
    ASSERT_FALSE(res.diagnostics.empty());
    EXPECT_EQ(res.diagnostics[0].line, 3);
}

} // namespace texc::app
