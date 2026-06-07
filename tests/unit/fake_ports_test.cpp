#include "fakes/fake_template_source.hpp"
#include "fakes/fake_console.hpp"
#include <gtest/gtest.h>

namespace texc::test {

TEST(FakeTemplateSource, LoadAndList) {
    FakeTemplateSource src;
    src.add("article", "Hello {{TITLE}}", "builtin", "Article template");
    auto t = src.load_template("article");
    ASSERT_TRUE(t.has_value());
    EXPECT_NE(t->find("{{TITLE}}"), std::string::npos);
    EXPECT_FALSE(src.load_template("missing").has_value());
    auto list = src.list_templates();
    ASSERT_EQ(list.size(), 1u);
    EXPECT_EQ(list[0].name, "article");
}

TEST(FakeConsole, CapturesOutputAndProvidesInput) {
    FakeConsole c(true);
    c.push_input("My Project");
    c.write_out("prompt> ");
    c.write_err("warn\n");
    std::string line;
    EXPECT_TRUE(c.read_line(line));
    EXPECT_EQ(line, "My Project");
    EXPECT_FALSE(c.read_line(line));
    EXPECT_EQ(c.out(), "prompt> ");
    EXPECT_EQ(c.err(), "warn\n");
    EXPECT_TRUE(c.is_interactive());
}

} // namespace texc::test
