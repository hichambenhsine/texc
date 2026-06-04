#include "texc/domain/project.hpp"
#include "texc/domain/diagnostic.hpp"
#include <gtest/gtest.h>

namespace texc::domain {

TEST(ProjectDomain, DocumentClassRoundTrip) {
    EXPECT_EQ(to_string(DocumentClass::Article), "article");
    EXPECT_EQ(to_string(DocumentClass::Report), "report");
    EXPECT_EQ(to_string(DocumentClass::Book), "book");
    EXPECT_EQ(to_string(DocumentClass::Beamer), "beamer");
    EXPECT_EQ(to_string(DocumentClass::Letter), "letter");
    EXPECT_EQ(to_string(DocumentClass::Cv), "cv");
    EXPECT_EQ(document_class_from_string("article"), DocumentClass::Article);
    EXPECT_EQ(document_class_from_string("REPORT"), DocumentClass::Report);
    EXPECT_EQ(document_class_from_string("unknown"), DocumentClass::Unknown);
    EXPECT_EQ(document_class_from_string("nope"), DocumentClass::Unknown);
}

TEST(ProjectDomain, DefaultTemplateForClass) {
    EXPECT_EQ(default_template_for(DocumentClass::Book), "book");
    EXPECT_EQ(default_template_for(DocumentClass::Unknown), "article");
}

TEST(ProjectDomain, ProjectConfigDefaults) {
    ProjectConfig cfg;
    EXPECT_EQ(cfg.compiler, "pdflatex");
    EXPECT_EQ(cfg.main, "main.tex");
    EXPECT_EQ(cfg.build_dir, "build");
    EXPECT_EQ(cfg.doc_class, DocumentClass::Article);
}

TEST(DiagnosticDomain, SeverityToString) {
    EXPECT_EQ(to_string(Severity::Error), "ERROR");
    EXPECT_EQ(to_string(Severity::Warning), "WARNING");
    EXPECT_EQ(to_string(Severity::Info), "INFO");
}

} // namespace texc::domain
