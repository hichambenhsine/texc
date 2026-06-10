#include "texc/domain/template_engine.hpp"
#include <gtest/gtest.h>

namespace texc::domain {

TEST(TemplateEngine, ReplacesKnownVariables) {
    TemplateEngine::Vars vars{{"TITLE", "My Paper"}, {"AUTHOR", "Alice"}, {"DATE", "2026-06-07"}, {"CLASS", "article"}, {"PROJECT_NAME", "my-paper"}};
    std::string in = std::string("\\title{{{TITLE}}}\n")
                   + "\\author{{{AUTHOR}}}\n"
                   + "\\date{{{DATE}}}\n"
                   + "\\documentclass{{{CLASS}}}\n"
                   + "% {{PROJECT_NAME}}";
    auto out = TemplateEngine::render(in, vars);
    EXPECT_NE(out.find("\\title{My Paper}"), std::string::npos);
    EXPECT_NE(out.find("\\author{Alice}"), std::string::npos);
    EXPECT_NE(out.find("\\documentclass{article}"), std::string::npos);
    EXPECT_NE(out.find("% my-paper"), std::string::npos);
}

TEST(TemplateEngine, LeavesUnknownAndMalformed) {
    TemplateEngine::Vars vars{{"A", "1"}};
    std::string in = std::string("{{A}} {{B}} {{");
    EXPECT_EQ(TemplateEngine::render(in, vars), "1 {{B}} {{");
}

} // namespace texc::domain
