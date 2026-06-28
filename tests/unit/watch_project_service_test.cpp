#include "texc/app/watch_project.hpp"
#include "fakes/in_memory_fs.hpp"
#include "fakes/fake_process_runner.hpp"
#include <gtest/gtest.h>

namespace texc::app {

TEST(WatchProjectService, TriggersBuildOnChange) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/p/build");
    fs.write_text("/p/texc.toml", "name=\"p\"\ncompiler=\"pdflatex\"\nmain=\"main.tex\"\nbuild_dir=\"build\"\nextra_flags=[]\npre_build=[]\npost_build=[]\n");
    fs.write_text("/p/main.tex", "v1");

    texc::test::FakeProcessRunner runner;
    runner.set_response("pdflatex", {0, "ok"});
    BuildProjectService builder(fs, runner);
    WatchProjectService watcher(fs, builder);

    int ticks = 0;
    WatchRequest req;
    req.project_dir = "/p";
    req.max_iterations = 2;
    req.sleep_ms = 0;
    req.sleep_fn = [&](int) {
        ++ticks;
        if (ticks == 1) {
            fs.write_text("/p/main.tex", "v2"); // change on first iteration
        }
    };

    auto res = watcher.watch(req);
    EXPECT_TRUE(res.ok);
    EXPECT_EQ(res.builds_triggered, 1);
    EXPECT_TRUE(runner.called("pdflatex"));
}

} // namespace texc::app
