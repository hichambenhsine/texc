#include "texc/adapters/outbound/local_fs.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <system_error>

namespace fs = std::filesystem;

namespace texc::adapters {

bool LocalFileSystem::exists(const std::string& path) const {
    std::error_code ec;
    return fs::exists(fs::path(path), ec);
}

bool LocalFileSystem::is_directory(const std::string& path) const {
    std::error_code ec;
    return fs::is_directory(fs::path(path), ec);
}

bool LocalFileSystem::create_directories(const std::string& path) {
    std::error_code ec;
    fs::create_directories(fs::path(path), ec);
    return !ec;
}

bool LocalFileSystem::write_text(const std::string& path, const std::string& content) {
    std::error_code ec;
    fs::path p(path);
    if (p.has_parent_path()) {
        fs::create_directories(p.parent_path(), ec);
        if (ec) return false;
    }
    std::ofstream ofs(p, std::ios::binary);
    if (!ofs) return false;
    ofs << content;
    return static_cast<bool>(ofs);
}

bool LocalFileSystem::read_text(const std::string& path, std::string& out) const {
    std::ifstream ifs(fs::path(path), std::ios::binary);
    if (!ifs) return false;
    out.assign(std::istreambuf_iterator<char>(ifs), std::istreambuf_iterator<char>());
    return true;
}

std::vector<texc::ports::FsNode> LocalFileSystem::list_directory(const std::string& path) const {
    std::vector<texc::ports::FsNode> nodes;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(fs::path(path), ec)) {
        texc::ports::FsNode n;
        n.is_directory = entry.is_directory(ec);
        n.name = entry.path().filename().string();
        nodes.push_back(std::move(n));
    }
    std::sort(nodes.begin(), nodes.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    return nodes;
}

std::int64_t LocalFileSystem::last_write_time_epoch_seconds(const std::string& path) const {
    std::error_code ec;
    auto ftime = fs::last_write_time(fs::path(path), ec);
    if (ec) return 0;
    const auto sys_now = std::chrono::system_clock::now();
    const auto file_now = fs::file_time_type::clock::now();
    const auto sctp = std::chrono::time_point_cast<std::chrono::seconds>(
        (ftime - file_now) + sys_now
    );
    return static_cast<std::int64_t>(sctp.time_since_epoch().count());
}

bool LocalFileSystem::remove_file(const std::string& path) {
    std::error_code ec;
    return fs::remove(fs::path(path), ec);
}

bool LocalFileSystem::remove_all(const std::string& path) {
    std::error_code ec;
    fs::remove_all(fs::path(path), ec);
    return !ec;
}

bool LocalFileSystem::copy_file(const std::string& from, const std::string& to) {
    std::error_code ec;
    fs::path dst(to);
    if (dst.has_parent_path()) {
        fs::create_directories(dst.parent_path(), ec);
        if (ec) return false;
    }
    fs::copy_file(fs::path(from), dst, fs::copy_options::overwrite_existing, ec);
    return !ec;
}

std::string LocalFileSystem::current_path() const {
    std::error_code ec;
    auto p = fs::current_path(ec);
    if (ec) return ".";
    return p.string();
}

std::string LocalFileSystem::absolute(const std::string& path) const {
    std::error_code ec;
    auto p = fs::absolute(fs::path(path), ec);
    if (ec) return path;
    return p.lexically_normal().string();
}

std::string LocalFileSystem::temp_directory() const {
    std::error_code ec;
    auto p = fs::temp_directory_path(ec);
    if (ec) return ".";
    return p.string();
}

} // namespace texc::adapters
