#pragma once
#include "texc/ports/process_runner.hpp"

namespace texc::adapters {

class SubprocessRunner final : public texc::ports::IProcessRunner {
public:
    texc::ports::ProcessResult run(const texc::ports::ProcessSpec& spec) override;
};

} // namespace texc::adapters
