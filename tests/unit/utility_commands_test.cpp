#include "adapters/inbound/cli/commands/utility_commands.hpp"
#include "fakes/in_memory_fs.hpp"
#include "fakes/fake_process_runner.hpp"
#include "fakes/fake_console.hpp"
#include "fakes/fake_template_source.hpp"
#include <gtest/gtest.h>
#include <sstream>

namespace texc::cli {

TEST(UtilityCommands, TemplatesDoctorStatsCompletions) {
    texc::test::FakeTemplateSource templates;
    templates.add("article", "Article", "builtin");
    templates.add("mytpl", "Mine", "user");
    TemplatesCommand tcmd(templates);
    testing::internal::CaptureStdout();
    EXPECT_EQ(tcmd.execute({}), 0);
    auto tout = testing::internal::GetCapturedStdout();
    EXPECT_NE(tout.find("article"), std::string::npos);
    EXPECT_NE(tout.find("[user]"), std::string::npos);

    texc::test::FakeProcessRunner runner;
    texc::ports::ProcessResult ok; ok.exit_code = 0; ok.output = "pdfTeX 3.14";
    texc::ports::ProcessResult miss; miss.exit_code = 127; miss.output = "not found";
    runner.set_handler([&](const texc::ports::ProcessSpec& spec) {
        if (spec.program == "pdflatex") return ok;
        return miss;
    });
    texc::app::DoctorService doctorSvc(runner);
    texc::test::FakeConsole console;
    DoctorCommand dcmd(doctorSvc, console);
    EXPECT_EQ(dcmd.execute({}), 0);
    EXPECT_NE(console.out().find("pdflatex"), std::string::npos);

    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/workspace/sections");
    fs.write_text("/workspace/main.tex", "\\section{Intro}\nHello world\n\\include{sections/a.tex}\n");
    fs.write_text("/workspace/sections/a.tex", "More words here % TODO fix\n");
    texc::app::StatsService statsSvc(fs);
    StatsCommand scmd(statsSvc, fs);
    testing::internal::CaptureStdout();
    EXPECT_EQ(scmd.execute({}), 0);
    auto sout = testing::internal::GetCapturedStdout();
    EXPECT_NE(sout.find("Words:"), std::string::npos);

    CompletionsCommand cc;
    testing::internal::CaptureStdout();
    EXPECT_EQ(cc.execute({"bash"}), 0);
    auto cout = testing::internal::GetCapturedStdout();
    EXPECT_NE(cout.find("complete -F"), std::string::npos);
}

} // namespace texc::cli
