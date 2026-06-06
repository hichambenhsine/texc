#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace texc::ports {

struct FsNode {
    bool is_directory = false;
    std::string name;
};

class IFileSystem {
public:
    virtual ~IFileSystem() = default;

    virtual bool exists(const std::string& path) const = 0;
    virtual bool is_directory(const std::string& path) const = 0;
    virtual bool create_directories(const std::string& path) = 0;
    virtual bool write_text(const std::string& path, const std::string& content) = 0;
    virtual bool read_text(const std::string& path, std::string& out) const = 0;
    virtual std::vector<FsNode> list_directory(const std::string& path) const = 0;
    virtual std::int64_t last_write_time_epoch_seconds(const std::string& path) const = 0;
    virtual bool remove_file(const std::string& path) = 0;
    virtual bool remove_all(const std::string& path) = 0;
    virtual bool copy_file(const std::string& from, const std::string& to) = 0;
    virtual std::string current_path() const = 0;
    virtual std::string absolute(const std::string& path) const = 0;
    virtual std::string temp_directory() const = 0;
};

} // namespace texc::ports
