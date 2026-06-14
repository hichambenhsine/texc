#include "texc/adapters/outbound/local_fs.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <filesystem>
#include <random>
#include <string>

namespace fs = std::filesystem;

namespace texc::adapters {

static std::string unique_temp_dir() {
    auto base = fs::temp_directory_path();
    std::mt19937_64 rng(static_cast<unsigned long long>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    for (int i = 0; i < 100; ++i) {
        auto p = base / ("texc-test-" + std::to_string(rng()));
        std::error_code ec;
        if (fs::create_directories(p, ec) && !ec) return p.string();
    }
    return (base / "texc-test-fallback").string();
}

TEST(LocalFileSystemIntegration, BasicOps) {
    LocalFileSystem lfs;
    auto dir = unique_temp_dir();
    auto file = (fs::path(dir) / "hello.txt").string();
    EXPECT_TRUE(lfs.create_directories(dir));
    EXPECT_TRUE(lfs.exists(dir));
    EXPECT_TRUE(lfs.is_directory(dir));
    EXPECT_TRUE(lfs.write_text(file, "hello"));
    std::string out;
    EXPECT_TRUE(lfs.read_text(file, out));
    EXPECT_EQ(out, "hello");
    EXPECT_GT(lfs.last_write_time_epoch_seconds(file), 0);

    auto sub = (fs::path(dir) / "sub").string();
    EXPECT_TRUE(lfs.create_directories(sub));
    auto copy = (fs::path(sub) / "copy.txt").string();
    EXPECT_TRUE(lfs.copy_file(file, copy));
    EXPECT_TRUE(lfs.exists(copy));

    auto nodes = lfs.list_directory(dir);
    EXPECT_GE(nodes.size(), 2u);

    EXPECT_TRUE(lfs.remove_file(file));
    EXPECT_FALSE(lfs.exists(file));
    EXPECT_TRUE(lfs.remove_all(dir));
    EXPECT_FALSE(lfs.exists(dir));
}

} // namespace texc::adapters
