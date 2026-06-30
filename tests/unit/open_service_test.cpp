#include "texc/app/open_service.hpp"
#include "fakes/in_memory_fs.hpp"
#include "fakes/fake_process_runner.hpp"
#include <gtest/gtest.h>

namespace texc::app {

TEST(OpenPdfService, OpensExistingPdf) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/p/build");
    fs.write_text("/p/build/main.pdf", "pdf");
    texc::test::FakeProcessRunner runner;
    runner.set_handler([](const texc::ports::ProcessSpec& spec) {
        (void)spec;
        return texc::ports::ProcessResult{0, "opened"};
    });

    OpenPdfService svc(fs, runner);
    auto res = svc.open("/p", "main.tex", "build");
    ASSERT_TRUE(res.ok) << res.message;
    ASSERT_EQ(runner.calls().size(), 1u);
}

TEST(OpenPdfService, FailsWhenPdfMissing) {
    texc::test::InMemoryFileSystem fs;
    texc::test::FakeProcessRunner runner;
    OpenPdfService svc(fs, runner);
    auto res = svc.open("/p", "main.tex", "build");
    EXPECT_FALSE(res.ok);
    EXPECT_TRUE(runner.calls().empty());
}

} // namespace texc::app
