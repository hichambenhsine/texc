#include "fakes/in_memory_fs.hpp"
#include <gtest/gtest.h>

namespace texc::test {

TEST(InMemoryFileSystem, WriteReadAndExists) {
    InMemoryFileSystem fs;
    EXPECT_TRUE(fs.create_directories("/workspace/proj/sections"));
    EXPECT_TRUE(fs.write_text("/workspace/proj/main.tex", "hello"));
    EXPECT_TRUE(fs.exists("/workspace/proj/main.tex"));
    EXPECT_TRUE(fs.exists("/workspace/proj/sections"));
    EXPECT_TRUE(fs.is_directory("/workspace/proj/sections"));
    std::string out;
    EXPECT_TRUE(fs.read_text("/workspace/proj/main.tex", out));
    EXPECT_EQ(out, "hello");
}

TEST(InMemoryFileSystem, ListCopyRemove) {
    InMemoryFileSystem fs;
    fs.write_text("/workspace/a.txt", "A");
    fs.write_text("/workspace/dir/b.txt", "B");
    auto nodes = fs.list_directory("/workspace");
    ASSERT_EQ(nodes.size(), 2u);
    // sorted by name: a.txt, dir
    EXPECT_FALSE(nodes[0].is_directory);
    EXPECT_EQ(nodes[0].name, "a.txt");
    EXPECT_TRUE(nodes[1].is_directory);
    EXPECT_EQ(nodes[1].name, "dir");

    EXPECT_TRUE(fs.copy_file("/workspace/a.txt", "/workspace/dir/a.txt"));
    std::string c;
    EXPECT_TRUE(fs.read_text("/workspace/dir/a.txt", c));
    EXPECT_EQ(c, "A");
    EXPECT_TRUE(fs.remove_file("/workspace/a.txt"));
    EXPECT_FALSE(fs.exists("/workspace/a.txt"));
    EXPECT_TRUE(fs.remove_all("/workspace/dir"));
    EXPECT_FALSE(fs.exists("/workspace/dir/b.txt"));
}

TEST(InMemoryFileSystem, MtimeIncrementsOnWrite) {
    InMemoryFileSystem fs;
    fs.write_text("/workspace/main.tex", "v1");
    auto t1 = fs.last_write_time_epoch_seconds("/workspace/main.tex");
    fs.write_text("/workspace/main.tex", "v2");
    auto t2 = fs.last_write_time_epoch_seconds("/workspace/main.tex");
    EXPECT_GT(t2, t1);
}

} // namespace texc::test
