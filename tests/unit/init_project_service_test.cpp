#include "texc/app/init_project.hpp"
#include "fakes/in_memory_fs.hpp"
#include <gtest/gtest.h>

namespace texc::app {

TEST(InitProjectService, CreatesTomlAndDetectsMain) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/workspace/existing");
    fs.write_text("/workspace/existing/main.tex", "\\documentclass{report}\n\\begin{document}Hi\\end{document}\n");

    InitProjectService svc(fs);
    auto res = svc.init({"/workspace/existing", "pdflatex"});
    ASSERT_TRUE(res.ok) << res.message;
    EXPECT_EQ(res.main_tex, "main.tex");
    EXPECT_TRUE(fs.exists("/workspace/existing/texc.toml"));
    std::string toml;
    ASSERT_TRUE(fs.read_text("/workspace/existing/texc.toml", toml));
    EXPECT_NE(toml.find("main = \"main.tex\""), std::string::npos);
    EXPECT_NE(toml.find("doc_class = \"report\""), std::string::npos);
}

TEST(InitProjectService, AutoDetectsOtherTexFile) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/workspace/proj");
    fs.write_text("/workspace/proj/paper.tex", "\\documentclass{article}\n\\begin{document}\\end{document}\n");
    InitProjectService svc(fs);
    auto res = svc.init({"/workspace/proj", "xelatex"});
    ASSERT_TRUE(res.ok) << res.message;
    EXPECT_EQ(res.main_tex, "paper.tex");
}

TEST(InitProjectService, DoesNotOverwriteExistingToml) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/workspace/proj");
    fs.write_text("/workspace/proj/texc.toml", "name = \"old\"\n");
    InitProjectService svc(fs);
    auto res = svc.init({"/workspace/proj", "pdflatex"});
    EXPECT_FALSE(res.ok);
}

} // namespace texc::app
