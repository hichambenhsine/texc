#pragma once
#include "texc/ports/console.hpp"

namespace texc::adapters {

class TerminalConsole final : public texc::ports::IConsole {
public:
    TerminalConsole();
    void write_out(const std::string& text) override;
    void write_err(const std::string& text) override;
    bool read_line(std::string& out) override;
    bool is_interactive() const override;

private:
    bool interactive_ = false;
};

} // namespace texc::adapters
