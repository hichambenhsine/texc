#include "init_command.hpp"
#include <iostream>

namespace texc::cli {

InitCommand::InitCommand(texc::app::InitProjectService& svc, texc::ports::IFileSystem& fs)
    : svc_(svc), fs_(fs) {}

int InitCommand::execute(const std::vector<std::string>& args) {
    std::string compiler = "pdflatex";
    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--compiler") {
            if (i + 1 >= args.size()) { std::cerr << "Missing value for --compiler\n"; return 2; }
            compiler = args[++i];
        } else {
            std::cerr << "Unknown option: " << args[i] << "\n";
            return 2;
        }
    }
    auto res = svc_.init({fs_.current_path(), compiler});
    if (!res.ok) {
        std::cerr << "Error: " << res.message << "\n";
        return 1;
    }
    std::cout << res.message << " (main: " << res.main_tex << ")\n";
    return 0;
}

} // namespace texc::cli
