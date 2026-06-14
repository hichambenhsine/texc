#pragma once
#include "texc/ports/file_system.hpp"

namespace texc::adapters {

class LocalFileSystem final : public texc::ports::IFileSystem {
public:
    bool exists(const std::string& path) const override;
    bool is_directory(const std::string& path) const override;
    bool create_directories(const std::string& path) override;
    bool write_text(const std::string& path, const std::string& content) override;
    bool read_text(const std::string& path, std::string& out) const override;
    std::vector<texc::ports::FsNode> list_directory(const std::string& path) const override;
    std::int64_t last_write_time_epoch_seconds(const std::string& path) const override;
    bool remove_file(const std::string& path) override;
    bool remove_all(const std::string& path) override;
    bool copy_file(const std::string& from, const std::string& to) override;
    std::string current_path() const override;
    std::string absolute(const std::string& path) const override;
    std::string temp_directory() const override;
};

} // namespace texc::adapters
