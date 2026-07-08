#include "adapters/inbound/cli/commands/watch_command.hpp"
#include "adapters/inbound/cli/commands/open_command.hpp"
#include "fakes/in_memory_fs.hpp"
#include "fakes/fake_process_runner.hpp"
#include "fakes/fake_console.hpp"
#include <gtest/gtest.h>

namespace texc::cli {

TEST(WatchCommand, OnceBuildsAndReturns) {
    texc::test::InMemoryFileSystem fs;
    texc::test::FakeProcessRunner runner;
    texc::test::FakeConsole console;
    texc::app::BuildProjectService buildSvc(fs, runner);

    fs.create_directories("/workspace/build");
    fs.write_text("/workspace/texc.toml",
        "name=\"p\"\nmain=\"main.tex\"\ncompiler=\"pdflatex\"\nbuild_dir=\"build\"\ndoc_class=\"article\"\n");
    fs.write_text("/workspace/main.tex", "hi\n");
    texc::ports::ProcessResult proc; proc.exit_code = 0; proc.output = "Output written on main.pdf";
    runner.set_response("pdflatex", proc);

    WatchCommand cmd(buildSvc, fs, console);
    int code = cmd.execute({"--once"});
    EXPECT_EQ(code, 0);
    EXPECT_NE(console.out().find("Build succeeded"), std::string::npos);
}

TEST(OpenCommand, OpensPdfPath) {
    texc::test::InMemoryFileSystem fs;
    texc::test::FakeProcessRunner runner;
    texc::app::OpenPdfService svc(fs, runner);
    fs.create_directories("/workspace/build");
    fs.write_text("/workspace/texc.toml",
        "name=\"p\"\nmain=\"main.tex\"\ncompiler=\"pdflatex\"\nbuild_dir=\"build\"\ndoc_class=\"article\"\n");
    fs.write_text("/workspace/build/main.pdf", "%PDF");

    runner.set_handler([&](const texc::ports::ProcessSpec& spec) {
        texc::ports::ProcessResult r; r.exit_code = 0; r.output = spec.program; return r;
    });

    OpenCommand cmd(svc, fs);
    testing::internal::CaptureStdout();
    int code = cmd.execute({});
    std::string out = testing::internal::GetCapturedStdout();
    EXPECT_EQ(code, 0);
    EXPECT_NE(out.find("Opened"), std::string::npos);
}

} // namespace texc::cli
