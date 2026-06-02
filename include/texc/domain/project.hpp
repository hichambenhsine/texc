#pragma once
#include <string>
#include <vector>

namespace texc::domain {

enum class DocumentClass { Article, Report, Book, Beamer, Letter, Cv, Unknown };

struct ProjectConfig {
    std::string name;
    DocumentClass doc_class = DocumentClass::Article;
    std::string compiler = "pdflatex";
    std::string main = "main.tex";
    std::string build_dir = "build";
    std::vector<std::string> extra_flags;
    std::vector<std::string> pre_build;
    std::vector<std::string> post_build;
};

struct GlobalConfig {
    std::string author;
    std::string compiler;
    std::string doc_class;
    std::string editor;
};

struct ProjectSpec {
    std::string name;
    std::string author;
    std::string date;
    DocumentClass doc_class = DocumentClass::Article;
    std::string template_name = "article";
    std::vector<std::string> sections;
    std::vector<std::string> chapters;
};

std::string to_string(DocumentClass cls);
DocumentClass document_class_from_string(const std::string& value);
std::string default_template_for(DocumentClass cls);

} // namespace texc::domain
