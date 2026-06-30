#pragma once
#include "texc/ports/file_system.hpp"
#include <cstddef>
#include <string>

namespace texc::app {

struct StatsResult {
    bool ok = false;
    std::string message;
    std::size_t file_count = 0;
    std::size_t section_count = 0;
    std::size_t chapter_count = 0;
    std::size_t word_count = 0;
    std::size_t todo_count = 0;
};

class StatsService {
public:
    explicit StatsService(texc::ports::IFileSystem& fs);
    StatsResult analyze(const std::string& project_dir) const;

private:
    texc::ports::IFileSystem& fs_;
};

} // namespace texc::app
