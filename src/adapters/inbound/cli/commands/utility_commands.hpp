#pragma once
#include "adapters/inbound/cli/command.hpp"
#include "adapters/inbound/cli/cli_util.hpp"
#include "texc/app/doctor_service.hpp"
#include "texc/app/stats_service.hpp"
#include "texc/ports/console.hpp"
#include "texc/ports/file_system.hpp"
#include "texc/ports/template_source.hpp"
#include <iostream>

namespace texc::cli {

class TemplatesCommand final : public ICommand {
public:
    explicit TemplatesCommand(texc::ports::ITemplateSource& templates) : templates_(templates) {}
    std::string name() const override { return "templates"; }
    std::string summary() const override { return "List available templates"; }
    std::string usage() const override { return "texc templates"; }
    int execute(const std::vector<std::string>& args) override {
        if (!args.empty()) { std::cerr << "Usage: " << usage() << "\n"; return 2; }
        auto list = templates_.list_templates();
        for (const auto& t : list) {
            std::cout << t.name;
            if (!t.description.empty()) std::cout << " - " << t.description;
            if (t.source == "user") std::cout << " [user]";
            std::cout << "\n";
        }
        return 0;
    }
private:
    texc::ports::ITemplateSource& templates_;
};

class DoctorCommand final : public ICommand {
public:
    DoctorCommand(texc::app::DoctorService& svc, texc::ports::IConsole& console) : svc_(svc), console_(console) {}
    std::string name() const override { return "doctor"; }
    std::string summary() const override { return "Check for required TeX tools"; }
    std::string usage() const override { return "texc doctor"; }
    int execute(const std::vector<std::string>& args) override {
        if (!args.empty()) { std::cerr << "Usage: " << usage() << "\n"; return 2; }
        auto rep = svc_.check();
        for (const auto& t : rep.tools) {
            console_.write_out((t.found ? "[OK]   " : "[MISS] ") + t.name + (t.version.empty() ? "" : " (" + t.version + ")") + "\n");
        }
        console_.write_out(rep.ok ? "All required tools found.\n" : "Some required tools are missing.\n");
        return rep.ok ? 0 : 1;
    }
private:
    texc::app::DoctorService& svc_;
    texc::ports::IConsole& console_;
};

class StatsCommand final : public ICommand {
public:
    StatsCommand(texc::app::StatsService& svc, texc::ports::IFileSystem& fs) : svc_(svc), fs_(fs) {}
    std::string name() const override { return "stats"; }
    std::string summary() const override { return "Show project word/section stats"; }
    std::string usage() const override { return "texc stats"; }
    int execute(const std::vector<std::string>& args) override {
        if (!args.empty()) { std::cerr << "Usage: " << usage() << "\n"; return 2; }
        auto r = svc_.analyze(fs_.current_path());
        if (!r.ok) { std::cerr << "Error: " << r.message << "\n"; return 1; }
        std::cout << "Words: " << r.word_count << "\n";
        std::cout << "Sections: " << r.section_count << "\n";
        std::cout << "Chapters: " << r.chapter_count << "\n";
        std::cout << "Files: " << r.file_count << "\n";
        std::cout << "TODOs: " << r.todo_count << "\n";
        return 0;
    }
private:
    texc::app::StatsService& svc_;
    texc::ports::IFileSystem& fs_;
};

class CompletionsCommand final : public ICommand {
public:
    CompletionsCommand() = default;
    std::string name() const override { return "completions"; }
    std::string summary() const override { return "Generate shell completions"; }
    std::string usage() const override { return "texc completions <bash|zsh|fish>"; }
    int execute(const std::vector<std::string>& args) override {
        if (args.size() != 1) { std::cerr << "Usage: " << usage() << "\n"; return 2; }
        const auto& sh = args[0];
        if (sh == "bash") {
            std::cout << "_texc_completions(){ COMPREPLY=( $(compgen -W \"new init add remove rename build clean watch open templates doctor stats completions --help --version\" -- \"${COMP_WORDS[COMP_CWORD]}\") ); }\n"
                         "complete -F _texc_completions texc\n";
            return 0;
        }
        if (sh == "zsh") {
            std::cout << "#compdef texc\n_arguments '1: :(new init add remove rename build clean watch open templates doctor stats completions --help --version)'\n";
            return 0;
        }
        if (sh == "fish") {
            std::cout << "complete -c texc -f -a 'new init add remove rename build clean watch open templates doctor stats completions --help --version'\n";
            return 0;
        }
        std::cerr << "Unsupported shell: " << sh << "\n";
        return 2;
    }
};

} // namespace texc::cli
