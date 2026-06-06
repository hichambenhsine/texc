#pragma once
#include "texc/ports/file_system.hpp"
#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace texc::test {

class InMemoryFileSystem final : public texc::ports::IFileSystem {
public:
    explicit InMemoryFileSystem(std::string cwd = "/workspace", std::string tmp = "/tmp")
        : cwd_(std::move(cwd)), tmp_(std::move(tmp)) {
        dirs_.insert(normalize(cwd_));
        dirs_.insert(normalize(tmp_));
        dirs_.insert("/");
    }

    bool exists(const std::string& path) const override {
        auto n = normalize(path);
        return files_.count(n) > 0 || dirs_.count(n) > 0;
    }

    bool is_directory(const std::string& path) const override {
        return dirs_.count(normalize(path)) > 0;
    }

    bool create_directories(const std::string& path) override {
        auto n = normalize(path);
        if (n.empty()) return false;
        std::string cur;
        std::stringstream ss(n);
        std::string part;
        while (std::getline(ss, part, '/')) {
            if (part.empty()) continue;
            cur += "/" + part;
            dirs_.insert(cur);
        }
        return true;
    }

    bool write_text(const std::string& path, const std::string& content) override {
        auto n = normalize(path);
        auto parent = parent_path(n);
        if (!parent.empty() && !is_directory(parent)) create_directories(parent);
        files_[n] = content;
        auto it = mtimes_.find(n);
        mtimes_[n] = (it == mtimes_.end() ? 1 : it->second + 1);
        return true;
    }

    bool read_text(const std::string& path, std::string& out) const override {
        auto n = normalize(path);
        auto it = files_.find(n);
        if (it == files_.end()) return false;
        out = it->second;
        return true;
    }

    std::vector<texc::ports::FsNode> list_directory(const std::string& path) const override {
        std::vector<texc::ports::FsNode> out;
        auto n = normalize(path);
        if (!is_directory(n)) return out;
        auto prefix = n == "/" ? std::string("/") : n + "/";
        std::map<std::string, bool> seen;
        for (const auto& [p, _] : files_) {
            if (p.rfind(prefix, 0) != 0) continue;
            auto rest = p.substr(prefix.size());
            auto slash = rest.find('/');
            auto name = slash == std::string::npos ? rest : rest.substr(0, slash);
            if (name.empty()) continue;
            bool is_dir = slash != std::string::npos;
            auto it = seen.find(name);
            if (it == seen.end()) seen[name] = is_dir;
            else if (is_dir) it->second = true;
        }
        for (const auto& d : dirs_) {
            if (d == n || d.rfind(prefix, 0) != 0) continue;
            auto rest = d.substr(prefix.size());
            auto slash = rest.find('/');
            auto name = slash == std::string::npos ? rest : rest.substr(0, slash);
            if (!name.empty()) seen[name] = true;
        }
        for (const auto& [name, is_dir] : seen) out.push_back({is_dir, name});
        std::sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.name < b.name; });
        return out;
    }

    std::int64_t last_write_time_epoch_seconds(const std::string& path) const override {
        auto it = mtimes_.find(normalize(path));
        return it == mtimes_.end() ? 0 : it->second;
    }

    bool remove_file(const std::string& path) override {
        auto n = normalize(path);
        mtimes_.erase(n);
        return files_.erase(n) > 0;
    }

    bool remove_all(const std::string& path) override {
        auto n = normalize(path);
        bool removed = false;
        for (auto it = files_.begin(); it != files_.end();) {
            if (it->first == n || it->first.rfind(n + "/", 0) == 0) { mtimes_.erase(it->first); it = files_.erase(it); removed = true; }
            else ++it;
        }
        for (auto it = dirs_.begin(); it != dirs_.end();) {
            if (*it == n || it->rfind(n + "/", 0) == 0) { it = dirs_.erase(it); removed = true; }
            else ++it;
        }
        return removed;
    }

    bool copy_file(const std::string& from, const std::string& to) override {
        std::string content;
        if (!read_text(from, content)) return false;
        return write_text(to, content);
    }

    std::string current_path() const override { return cwd_; }
    std::string absolute(const std::string& path) const override { return normalize(path); }
    std::string temp_directory() const override { return tmp_; }

    static std::string normalize(const std::string& path) {
        if (path.empty()) return "/";
        std::string p = path;
        for (auto& c : p) if (c == '\\') c = '/';
        std::vector<std::string> parts;
        std::stringstream ss(p);
        std::string part;
        while (std::getline(ss, part, '/')) {
            if (part.empty() || part == ".") continue;
            if (part == "..") { if (!parts.empty()) parts.pop_back(); continue; }
            parts.push_back(part);
        }
        std::string out;
        for (const auto& seg : parts) {
            out += "/";
            out += seg;
        }
        if (out.empty()) out = "/";
        return out;
    }

    static std::string parent_path(const std::string& path) {
        auto n = normalize(path);
        auto pos = n.find_last_of('/');
        if (pos == std::string::npos || pos == 0) return "/";
        return n.substr(0, pos);
    }

private:
    std::string cwd_;
    std::string tmp_;
    std::map<std::string, std::string> files_;
    std::map<std::string, std::int64_t> mtimes_;
    std::set<std::string> dirs_;
};

} // namespace texc::test
