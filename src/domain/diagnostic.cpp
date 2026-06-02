#include "texc/domain/diagnostic.hpp"

namespace texc::domain {

std::string to_string(Severity s) {
    switch (s) {
        case Severity::Error: return "ERROR";
        case Severity::Warning: return "WARNING";
        case Severity::Info: return "INFO";
    }
    return "INFO";
}

} // namespace texc::domain
