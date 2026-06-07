#include "texc/domain/toml_parser.hpp"
#include <gtest/gtest.h>

namespace texc::domain {

TEST(TomlParser, ParsesBasicConfig) {
    const std::string toml = R"(
name = "myproj"
compiler = "xelatex"
main = "main.tex"
build_dir = "build"
extra_flags = ["-shell-escape", "-interaction=nonstopmode"]
pre_build = []
post_build = ["echo done"]
# comment
)";
    auto t = TomlParser::parse(toml);
    EXPECT_EQ(t["name"].as_string(), "myproj");
    EXPECT_EQ(t["compiler"].as_string(), "xelatex");
    ASSERT_TRUE(t["extra_flags"].is_array());
    EXPECT_EQ(t["extra_flags"].as_array().size(), 2u);
    EXPECT_EQ(t["extra_flags"].as_array()[0].as_string(), "-shell-escape");
}

TEST(TomlParser, ParsesTablesAndBooleans) {
    const std::string toml = R"(
[template]
name = "article"
draft = true
fancy = false
)";
    auto t = TomlParser::parse(toml);
    ASSERT_TRUE(t["template"].is_table());
    const auto& tpl = t["template"].as_table();
    EXPECT_EQ(tpl.at("name").as_string(), "article");
    EXPECT_TRUE(tpl.at("draft").as_bool());
    EXPECT_FALSE(tpl.at("fancy").as_bool());
}

TEST(TomlParser, SerializeRoundTrip) {
    TomlTable t;
    t["name"] = TomlValue("demo");
    t["compiler"] = TomlValue("pdflatex");
    t["extra_flags"] = TomlValue(TomlArray{TomlValue("-halt-on-error")});
    TomlTable meta;
    meta["author"] = TomlValue("Alice");
    t["meta"] = TomlValue(meta);
    auto s = TomlParser::serialize(t);
    auto parsed = TomlParser::parse(s);
    EXPECT_EQ(parsed["name"].as_string(), "demo");
    EXPECT_EQ(parsed["compiler"].as_string(), "pdflatex");
    ASSERT_TRUE(parsed["meta"].is_table());
    EXPECT_EQ(parsed["meta"].as_table().at("author").as_string(), "Alice");
}

TEST(TomlParser, InvalidInputThrows) {
    EXPECT_THROW(TomlParser::parse("name = "), std::runtime_error);
    EXPECT_THROW(TomlParser::parse("= \"x\""), std::runtime_error);
}

} // namespace texc::domain
