#include "texc/domain/project.hpp"
#include <algorithm>
#include <cctype>

namespace texc::domain {

std::string to_string(DocumentClass cls) {
    switch (cls) {
        case DocumentClass::Article: return "article";
        case DocumentClass::Report: return "report";
        case DocumentClass::Book: return "book";
        case DocumentClass::Beamer: return "beamer";
        case DocumentClass::Letter: return "letter";
        case DocumentClass::Cv: return "cv";
        case DocumentClass::Unknown: return "unknown";
    }
    return "unknown";
}

DocumentClass document_class_from_string(const std::string& value) {
    std::string v = value;
    std::transform(v.begin(), v.end(), v.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (v == "article") return DocumentClass::Article;
    if (v == "report") return DocumentClass::Report;
    if (v == "book") return DocumentClass::Book;
    if (v == "beamer") return DocumentClass::Beamer;
    if (v == "letter") return DocumentClass::Letter;
    if (v == "cv") return DocumentClass::Cv;
    return DocumentClass::Unknown;
}

std::string default_template_for(DocumentClass cls) {
    return to_string(cls == DocumentClass::Unknown ? DocumentClass::Article : cls);
}

} // namespace texc::domain
