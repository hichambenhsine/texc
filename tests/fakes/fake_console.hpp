#pragma once
#include "texc/ports/console.hpp"
#include <deque>
#include <string>

namespace texc::test {

class FakeConsole final : public texc::ports::IConsole {
public:
    explicit FakeConsole(bool interactive = false) : interactive_(interactive) {}
    void write_out(const std::string& text) override { out_ += text; }
    void write_err(const std::string& text) override { err_ += text; }
    bool read_line(std::string& out) override {
        if (inputs_.empty()) return false;
        out = inputs_.front();
        inputs_.pop_front();
        return true;
    }
    bool is_interactive() const override { return interactive_; }
    void push_input(const std::string& line) { inputs_.push_back(line); }
    const std::string& out() const { return out_; }
    const std::string& err() const { return err_; }

private:
    bool interactive_ = false;
    std::deque<std::string> inputs_;
    std::string out_;
    std::string err_;
};

} // namespace texc::test
