#include "texc/adapters/outbound/subprocess_runner.hpp"
#include <gtest/gtest.h>
#include <filesystem>

namespace fs = std::filesystem;

namespace texc::adapters {

TEST(SubprocessRunnerIntegration, RunsCommandAndCapturesOutput) {
    SubprocessRunner runner;
#if defined(_WIN32)
    texc::ports::ProcessSpec spec;
    spec.program = "cmd";
    spec.args = {"/C", "echo", "hello-texc"};
#else
    texc::ports::ProcessSpec spec;
    spec.program = "/bin/sh";
    spec.args = {"-c", "echo hello-texc"};
#endif
    auto r = runner.run(spec);
    EXPECT_EQ(r.exit_code, 0);
    EXPECT_NE(r.output.find("hello-texc"), std::string::npos);
}

TEST(SubprocessRunnerIntegration, ReturnsNonZeroForMissingCommand) {
    SubprocessRunner runner;
    texc::ports::ProcessSpec spec;
    spec.program = "definitely-not-a-real-texc-command-12345";
    auto r = runner.run(spec);
    EXPECT_NE(r.exit_code, 0);
}

} // namespace texc::adapters
