#pragma once
#include "command.hpp"
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace texc::cli {

class CommandRegistry {
public:
    void register_command(std::unique_ptr<ICommand> cmd) {
        if (!cmd) return;
        const std::string n = cmd->name();
        by_name_[n] = cmd.get();
        owned_.push_back(std::move(cmd));
    }

    ICommand* find(const std::string& name) const {
        auto it = by_name_.find(name);
        return it == by_name_.end() ? nullptr : it->second;
    }

    std::vector<ICommand*> all() const {
        std::vector<ICommand*> out;
        out.reserve(owned_.size());
        for (const auto& c : owned_) out.push_back(c.get());
        return out;
    }

private:
    std::vector<std::unique_ptr<ICommand>> owned_;
    std::map<std::string, ICommand*> by_name_;
};

} // namespace texc::cli
