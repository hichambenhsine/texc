#include <gtest/gtest.h>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

std::string read_file(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

std::string quote(const std::string& s) {
#ifdef _WIN32
    return "\"" + s + "\"";
#else
    return "'" + s + "'";
#endif
}

} // namespace

TEST(CliEndToEnd, NewInitBuildCleanFlowWithIsolatedHome) {
#ifndef TEXC_BIN
    GTEST_SKIP() << "TEXC_BIN not defined";
#else
    namespace fs = std::filesystem;
    const fs::path bin = fs::path(TEXC_BIN);
    ASSERT_TRUE(fs::exists(bin));

    const fs::path root = fs::temp_directory_path() / "texc_e2e_test";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "home");
    fs::create_directories(root / "work");

    // Provide fake toolchain via PATH so build can succeed deterministically.
    const fs::path fakebin = root / "fakebin";
    fs::create_directories(fakebin);
#ifdef _WIN32
    // On Windows tests run in WSL/Linux build here; skip if not POSIX.
    GTEST_SKIP() << "POSIX shell test";
#else
    {
        std::ofstream f(fakebin / "pdflatex");
        f << "#!/usr/bin/env bash\n"
             "outdir=.\n"
             "main=main.tex\n"
             "for ((i=1;i<=$#;i++)); do arg=${!i}; if [[ $arg == -output-directory=* ]]; then outdir=${arg#-output-directory=}; fi; done\n"
             "last=${!#}\n"
             "base=$(basename \"$last\" .tex)\n"
             "mkdir -p \"$outdir\"\n"
             "echo 'Output written on '$base'.pdf' > \"$outdir/$base.log\"\n"
             "echo 'fake pdf' > \"$outdir/$base.pdf\"\n"
             "exit 0\n";
    }
    fs::permissions(fakebin / "pdflatex", fs::perms::owner_exec | fs::perms::owner_read | fs::perms::owner_write, ec);

    auto run = [&](const std::string& cmd, const fs::path& cwd) {
        std::string full = "cd " + quote(cwd.string()) + " && HOME=" + quote((root / "home").string()) +
                           " PATH=" + quote(fakebin.string() + ":" + std::string(std::getenv("PATH") ? std::getenv("PATH") : "")) +
                           " " + cmd;
        return std::system(full.c_str());
    };

    // texc new
    int rc = run(quote(bin.string()) + " new mypaper --class article --author Alice", root / "work");
    ASSERT_EQ(rc, 0);
    ASSERT_TRUE(fs::exists(root / "work" / "mypaper" / "main.tex"));
    ASSERT_TRUE(fs::exists(root / "work" / "mypaper" / "texc.toml"));
    auto maintex = read_file(root / "work" / "mypaper" / "main.tex");
    EXPECT_NE(maintex.find("Alice"), std::string::npos);

    // texc add section
    rc = run(quote(bin.string()) + " add section intro", root / "work" / "mypaper");
    ASSERT_EQ(rc, 0);
    EXPECT_TRUE(fs::exists(root / "work" / "mypaper" / "sections" / "intro.tex"));

    // texc build
    rc = run(quote(bin.string()) + " build", root / "work" / "mypaper");
    ASSERT_EQ(rc, 0);
    EXPECT_TRUE(fs::exists(root / "work" / "mypaper" / "build" / "main.pdf"));

    // texc stats
    rc = run(quote(bin.string()) + " stats", root / "work" / "mypaper");
    ASSERT_EQ(rc, 0);

    // texc clean
    rc = run(quote(bin.string()) + " clean --all", root / "work" / "mypaper");
    ASSERT_EQ(rc, 0);
    EXPECT_FALSE(fs::exists(root / "work" / "mypaper" / "build" / "main.pdf"));

    fs::remove_all(root, ec);
#endif
#endif
}
