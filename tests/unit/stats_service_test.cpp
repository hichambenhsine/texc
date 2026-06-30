#include "texc/app/stats_service.hpp"
#include "fakes/in_memory_fs.hpp"
#include <gtest/gtest.h>

namespace texc::app {

TEST(StatsService, CountsTexFilesWordsAndTodos) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/p/sections");
    fs.write_text("/p/main.tex", "\\documentclass{article}\n\\begin{document}\n\\section{Intro}\nHello world.\n\\input{sections/a.tex}\n\\end{document}\n");
    fs.write_text("/p/sections/a.tex", "\\section{A}\nTODO write this. FIXME later.\n");

    StatsService svc(fs);
    auto res = svc.analyze("/p");
    ASSERT_TRUE(res.ok) << res.message;
    EXPECT_EQ(res.file_count, 2u);
    EXPECT_GE(res.word_count, 4u);
    EXPECT_EQ(res.section_count, 2u);
    EXPECT_EQ(res.todo_count, 2u);
}

} // namespace texc::app
