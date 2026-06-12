#pragma once
#include <cstddef>
#include <string>

namespace texc::domain {

class TexAnalyzer {
public:
    static bool has_input(const std::string& tex, const std::string& path);
    static std::string ensure_input(const std::string& tex, const std::string& input_path);
    static std::string remove_input(const std::string& tex, const std::string& input_path);
    static std::string rename_input(const std::string& tex, const std::string& old_path, const std::string& new_path);

    static bool has_package(const std::string& tex, const std::string& package);
    static std::string ensure_package(const std::string& tex, const std::string& package);

    static std::string ensure_biblatex(const std::string& tex, const std::string& bibfile = "references.bib");
    static std::string extract_document_class(const std::string& tex);

    static std::size_t count_words(const std::string& tex);
    static std::size_t count_todos(const std::string& tex);
    static std::size_t count_sections(const std::string& tex);
    static std::size_t count_chapters(const std::string& tex);
};

} // namespace texc::domain
