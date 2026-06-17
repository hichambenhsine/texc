#include "texc/adapters/outbound/disk_template_source.hpp"
#include "fakes/in_memory_fs.hpp"
#include <gtest/gtest.h>

namespace texc::adapters {

TEST(DiskTemplateSource, ListsAndLoadsBuiltins) {
    texc::test::InMemoryFileSystem fs;
    DiskTemplateSource src(fs);
    auto list = src.list_templates();
    EXPECT_GE(list.size(), 6u);
    bool has_article = false;
    for (const auto& t : list) if (t.name == "article" && t.source == "builtin") has_article = true;
    EXPECT_TRUE(has_article);

    auto article = src.load_template("article");
    ASSERT_TRUE(article.has_value());
    EXPECT_NE(article->find("{{TITLE}}"), std::string::npos);
    EXPECT_NE(article->find("\\documentclass"), std::string::npos);

    EXPECT_FALSE(src.load_template("does-not-exist").has_value());
}

TEST(DiskTemplateSource, DiscoversUserTemplates) {
    texc::test::InMemoryFileSystem fs;
    fs.create_directories("/home/u/.config/texc/templates/mytpl");
    fs.write_text("/home/u/.config/texc/templates/mytpl/main.tex", "User {{PROJECT_NAME}}");
    fs.write_text("/home/u/.config/texc/templates/mytpl/template.toml", "description = \"My custom template\"\n");

    DiskTemplateSource src(fs, "/home/u/.config/texc/templates");
    auto list = src.list_templates();
    bool found = false;
    for (const auto& t : list) {
        if (t.name == "mytpl") {
            found = true;
            EXPECT_EQ(t.source, "user");
            EXPECT_EQ(t.description, "My custom template");
        }
    }
    EXPECT_TRUE(found);
    auto tpl = src.load_template("mytpl");
    ASSERT_TRUE(tpl.has_value());
    EXPECT_NE(tpl->find("User {{PROJECT_NAME}}"), std::string::npos);
}

} // namespace texc::adapters
