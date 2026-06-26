#include "texc/app/clean_project.hpp"
#include "fakes/in_memory_fs.hpp"
#include <gtest/gtest.h>

namespace texc::app {

TEST(CleanProjectService, RemovesAuxFilesButKeepsTexAndPdfByDefault) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/p/build");
    fs.write_text("/p/main.tex", "tex");
    fs.write_text("/p/main.log", "log");
    fs.write_text("/p/build/main.aux", "aux");
    fs.write_text("/p/build/main.pdf", "pdf");
    fs.write_text("/p/build/main.toc", "toc");

    CleanProjectService svc(fs);
    auto res = svc.clean({"/p", "build", false});
    ASSERT_TRUE(res.ok);
    EXPECT_FALSE(fs.exists("/p/main.log"));
    EXPECT_FALSE(fs.exists("/p/build/main.aux"));
    EXPECT_FALSE(fs.exists("/p/build/main.toc"));
    EXPECT_TRUE(fs.exists("/p/main.tex"));
    EXPECT_TRUE(fs.exists("/p/build/main.pdf"));
}

TEST(CleanProjectService, AllRemovesPdfToo) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/p/build");
    fs.write_text("/p/build/main.pdf", "pdf");
    fs.write_text("/p/build/main.aux", "aux");
    CleanProjectService svc(fs);
    auto res = svc.clean({"/p", "build", true});
    ASSERT_TRUE(res.ok);
    EXPECT_FALSE(fs.exists("/p/build/main.pdf"));
    EXPECT_FALSE(fs.exists("/p/build/main.aux"));
}

} // namespace texc::app
