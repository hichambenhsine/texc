#include "adapters/inbound/cli/commands/build_clean_command.hpp"
#include "fakes/in_memory_fs.hpp"
#include "fakes/fake_process_runner.hpp"
#include "fakes/fake_console.hpp"
#include <gtest/gtest.h>

namespace texc::cli {

TEST(BuildCleanCommands, BuildReportsDiagnosticsAndCleans) {
    texc::test::InMemoryFileSystem fs;
    texc::test::FakeProcessRunner runner;
    texc::test::FakeConsole console;
    texc::app::BuildProjectService buildSvc(fs, runner);
    texc::app::CleanProjectService cleanSvc(fs);

    fs.create_directories("/workspace/build");
    fs.write_text("/workspace/texc.toml",
        "name=\"p\"\nmain=\"main.tex\"\ncompiler=\"pdflatex\"\nbuild_dir=\"build\"\ndoc_class=\"article\"\n");
    fs.write_text("/workspace/main.tex", "\\documentclass{article}\\begin{document}Hi\\end{document}\n");

    texc::ports::ProcessResult proc;
    proc.exit_code = 0;
    proc.output = "Output written on main.pdf";
    runner.set_response("pdflatex", proc);

    BuildCommand buildCmd(buildSvc, fs, console);
    int code = buildCmd.execute({});
    EXPECT_EQ(code, 0);
    EXPECT_NE(console.out().find("Build succeeded"), std::string::npos);

    fs.write_text("/workspace/build/main.aux", "aux");
    CleanCommand cleanCmd(cleanSvc, fs);
    testing::internal::CaptureStdout();
    code = cleanCmd.execute({});
    std::string out = testing::internal::GetCapturedStdout();
    EXPECT_EQ(code, 0);
    EXPECT_FALSE(fs.exists("/workspace/build/main.aux"));
}

} // namespace texc::cli
