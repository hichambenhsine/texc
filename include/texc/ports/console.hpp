#pragma once
#include <string>

namespace texc::ports {

class IConsole {
public:
    virtual ~IConsole() = default;
    virtual void write_out(const std::string& text) = 0;
    virtual void write_err(const std::string& text) = 0;
    virtual bool read_line(std::string& out) = 0;
    virtual bool is_interactive() const = 0;
};

} // namespace texc::ports
