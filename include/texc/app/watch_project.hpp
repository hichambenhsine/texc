#pragma once
#include "texc/app/build_project.hpp"
#include <cstdint>
#include <functional>
#include <map>
#include <string>

namespace texc::app {

struct WatchRequest {
    std::string project_dir;
    int max_iterations = -1; // -1 = infinite (not for tests)
    int sleep_ms = 0;        // for real use; 0 in tests
    std::function<void(int)> sleep_fn; // injectable for tests
};

struct WatchResult {
    bool ok = false;
    std::string message;
    int builds_triggered = 0;
};

class WatchProjectService {
public:
    WatchProjectService(texc::ports::IFileSystem& fs, BuildProjectService& builder);
    WatchResult watch(const WatchRequest& req);

private:
    std::map<std::string, std::int64_t> snapshot(const std::string& project_dir) const;
    texc::ports::IFileSystem& fs_;
    BuildProjectService& builder_;
};

} // namespace texc::app
