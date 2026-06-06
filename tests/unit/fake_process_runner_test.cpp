#include "fakes/fake_process_runner.hpp"
#include <gtest/gtest.h>

namespace texc::test {

TEST(FakeProcessRunner, ReturnsConfiguredResponseAndRecordsCalls) {
    FakeProcessRunner pr;
    pr.set_response("pdflatex", {0, "ok"});
    texc::ports::ProcessSpec spec{"pdflatex", {"-interaction=nonstopmode", "main.tex"}, "/proj"};
    auto r = pr.run(spec);
    EXPECT_EQ(r.exit_code, 0);
    EXPECT_EQ(r.output, "ok");
    ASSERT_EQ(pr.calls().size(), 1u);
    EXPECT_EQ(pr.calls()[0].spec.program, "pdflatex");
    EXPECT_TRUE(pr.called("pdflatex"));
    EXPECT_FALSE(pr.called("biber"));
}

TEST(FakeProcessRunner, DefaultNotFoundAndHandler) {
    FakeProcessRunner pr;
    auto r = pr.run({"missing", {}, "."});
    EXPECT_EQ(r.exit_code, 127);
    pr.set_handler([](const texc::ports::ProcessSpec& s) {
        return texc::ports::ProcessResult{42, s.program + "-handled"};
    });
    auto r2 = pr.run({"anything", {}, "."});
    EXPECT_EQ(r2.exit_code, 42);
    EXPECT_EQ(r2.output, "anything-handled");
}

} // namespace texc::test
