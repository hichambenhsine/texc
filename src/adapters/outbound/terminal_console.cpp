#include "texc/adapters/outbound/terminal_console.hpp"
#include <iostream>

#if defined(_WIN32)
  #include <io.h>
  #define TEXC_ISATTY _isatty
  #define TEXC_FILENO _fileno
#else
  #include <unistd.h>
  #define TEXC_ISATTY isatty
  #define TEXC_FILENO fileno
#endif

namespace texc::adapters {

TerminalConsole::TerminalConsole() {
    interactive_ = (TEXC_ISATTY(TEXC_FILENO(stdin)) != 0) && (TEXC_ISATTY(TEXC_FILENO(stdout)) != 0);
}

void TerminalConsole::write_out(const std::string& text) {
    std::cout << text;
    std::cout.flush();
}

void TerminalConsole::write_err(const std::string& text) {
    std::cerr << text;
    std::cerr.flush();
}

bool TerminalConsole::read_line(std::string& out) {
    if (!std::getline(std::cin, out)) return false;
    // trim trailing CR for Windows-style input
    if (!out.empty() && out.back() == '\r') out.pop_back();
    return true;
}

bool TerminalConsole::is_interactive() const {
    return interactive_;
}

} // namespace texc::adapters
