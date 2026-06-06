#pragma once
#include "texc/ports/process_runner.hpp"
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace texc::test {

class FakeProcessRunner final : public texc::ports::IProcessRunner {
public:
    struct Call {
        texc::ports::ProcessSpec spec;
    };

    void set_response(const std::string& program, texc::ports::ProcessResult result) {
        responses_[program] = std::move(result);
    }

    void set_handler(std::function<texc::ports::ProcessResult(const texc::ports::ProcessSpec&)> handler) {
        handler_ = std::move(handler);
    }

    texc::ports::ProcessResult run(const texc::ports::ProcessSpec& spec) override {
        calls_.push_back({spec});
        if (handler_) return handler_(spec);
        auto it = responses_.find(spec.program);
        if (it != responses_.end()) return it->second;
        texc::ports::ProcessResult r;
        r.exit_code = 127;
        r.output = "command not found: " + spec.program;
        return r;
    }

    const std::vector<Call>& calls() const { return calls_; }

    bool called(const std::string& program) const {
        for (const auto& c : calls_) if (c.spec.program == program) return true;
        return false;
    }

private:
    std::map<std::string, texc::ports::ProcessResult> responses_;
    std::function<texc::ports::ProcessResult(const texc::ports::ProcessSpec&)> handler_;
    std::vector<Call> calls_;
};

} // namespace texc::test
