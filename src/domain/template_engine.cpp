#include "texc/domain/template_engine.hpp"
#include <cctype>

namespace texc::domain {

std::string TemplateEngine::render(const std::string& input, const Vars& vars) {
    std::string out;
    out.reserve(input.size());
    for (size_t i = 0; i < input.size(); ++i) {
        if (i + 1 < input.size() && input[i] == '{' && input[i + 1] == '{') {
            bool wrapped = false;
            size_t j = i + 2;
            if (j < input.size() && input[j] == '{') {
                size_t k = j + 1;
                while (k < input.size() && (std::isalnum(static_cast<unsigned char>(input[k])) || input[k] == '_')) ++k;
                if (k + 2 < input.size() && input[k] == '}' && input[k + 1] == '}' && input[k + 2] == '}') {
                    wrapped = true;
                    j = j + 1;
                }
            }
            size_t key_start = j;
            while (j < input.size() && (std::isalnum(static_cast<unsigned char>(input[j])) || input[j] == '_')) ++j;
            if (j > key_start && j + 1 < input.size() && input[j] == '}' && input[j + 1] == '}') {
                std::string key = input.substr(key_start, j - key_start);
                auto it = vars.find(key);
                if (it != vars.end()) {
                    if (wrapped) out.push_back('{');
                    out += it->second;
                    if (wrapped) out.push_back('}');
                    i = j + 1 + (wrapped ? 1 : 0);
                    continue;
                }
            }
            auto end = input.find("}}", i + 2);
            if (end != std::string::npos) {
                std::string key = input.substr(i + 2, end - (i + 2));
                auto it = vars.find(key);
                if (it != vars.end()) {
                    out += it->second;
                    i = end + 1;
                    continue;
                }
                out += "{{";
                out += key;
                out += "}}";
                i = end + 1;
                continue;
            }
        }
        out.push_back(input[i]);
    }
    return out;
}

} // namespace texc::domain
