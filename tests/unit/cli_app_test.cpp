#include "adapters/inbound/cli/cli_app.hpp"
#include "fakes/fake_console.hpp"
#include "fakes/fake_process_runner.hpp"
#include "fakes/in_memory_fs.hpp"
#include <gtest/gtest.h>
#include <memory>

namespace texc::cli {

class HelloCommand final : public ICommand {
public:
    std::string name() const override { return "hello"; }
    std::string summary() const override { return "Say hello"; }
    std::string usage() const override { return "texc hello"; }
    int execute(const std::vector<std::string>&) override { ++calls; return 0; }
    int calls = 0;
};

TEST(CliApp, RunsRegisteredCommandAndHelpVersion) {
    texc::test::FakeConsole console;
    texc::test::FakeProcessRunner runner;
    texc::test::InMemoryFileSystem fs;
    CommandRegistry reg;
    auto cmd = std::make_unique<HelloCommand>();
    auto* ptr = cmd.get();
    reg.register_command(std::move(cmd));

    CliApp app(reg, console, runner, fs);
    EXPECT_EQ(app.run({"texc", "--version"}), 0);
    EXPECT_NE(console.out().find("texc 1.0.0"), std::string::npos);

    texc::test::FakeConsole c2;
    CliApp app2(reg, c2, runner, fs);
    EXPECT_EQ(app2.run({"texc", "--help"}), 0);
    EXPECT_NE(c2.out().find("hello"), std::string::npos);

    texc::test::FakeConsole c3;
    CliApp app3(reg, c3, runner, fs);
    EXPECT_EQ(app3.run({"texc", "hello"}), 0);
    EXPECT_EQ(ptr->calls, 1);
}

TEST(CliApp, FallsBackToExternalPlugin) {
    texc::test::FakeConsole console;
    texc::test::FakeProcessRunner runner;
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/plugins");
    fs.write_text("/plugins/texc-fmt", "plugin"); // existence marker

    runner.set_handler([](const texc::ports::ProcessSpec& spec) {
        if (spec.program.find("texc-fmt") != std::string::npos) {
            return texc::ports::ProcessResult{0, "formatted"};
        }
        return texc::ports::ProcessResult{127, "missing"};
    });

    CommandRegistry reg;
    CliApp app(reg, console, runner, fs, "/plugins", "");
    int code = app.run({"texc", "fmt", "--check"});
    EXPECT_EQ(code, 0);
    EXPECT_NE(console.out().find("formatted"), std::string::npos);
    ASSERT_FALSE(runner.calls().empty());
    EXPECT_EQ(runner.calls()[0].spec.args.size(), 1u);
}

} // namespace texc::cli
