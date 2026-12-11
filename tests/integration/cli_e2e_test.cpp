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

std::string get_env(const std::string& name) {
    const char* v = std::getenv(name.c_str());
    return v ? std::string(v) : std::string();
}

void set_env(const std::string& name, const std::string& value) {
#ifdef _WIN32
    _putenv_s(name.c_str(), value.c_str());
#else
    setenv(name.c_str(), value.c_str(), 1);
#endif
}

void unset_env(const std::string& name) {
#ifdef _WIN32
    _putenv_s(name.c_str(), "");
#else
    unsetenv(name.c_str());
#endif
}

struct EnvGuard {
    std::filesystem::path old_cwd;
    std::string old_home;
    std::string old_userprofile;
    std::string old_path;

    EnvGuard()
        : old_cwd(std::filesystem::current_path()),
          old_home(get_env("HOME")),
          old_userprofile(get_env("USERPROFILE")),
          old_path(get_env("PATH")) {}

    ~EnvGuard() {
        std::error_code ec;
        std::filesystem::current_path(old_cwd, ec);
        if (old_home.empty()) unset_env("HOME"); else set_env("HOME", old_home);
        if (old_userprofile.empty()) unset_env("USERPROFILE"); else set_env("USERPROFILE", old_userprofile);
        if (old_path.empty()) unset_env("PATH"); else set_env("PATH", old_path);
    }
};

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
    {
        std::ofstream f(fakebin / "pdflatex.cmd");
        f << "@echo off\r\n"
             "set outdir=build\r\n"
             "set base=main\r\n"
             "if not exist \"%outdir%\" mkdir \"%outdir%\"\r\n"
             "> \"%outdir%\\%base%.log\" echo Output written on %base%.pdf\r\n"
             "> \"%outdir%\\%base%.pdf\" echo fake pdf\r\n"
             "exit /b 0\r\n";
    }
    const char path_sep = ';';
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
    const char path_sep = ':';
#endif

    EnvGuard guard;
    set_env("HOME", (root / "home").string());
    set_env("USERPROFILE", (root / "home").string());
    set_env("PATH", fakebin.string() + std::string(1, path_sep) + guard.old_path);

    auto run = [&](const std::string& cmd, const fs::path& cwd) -> int {
        std::error_code ec2;
        fs::current_path(cwd, ec2);
        if (ec2) return -1;
        return std::system(cmd.c_str());
    };

    const std::string texc = bin.string();

    // texc new
    int rc = run("\"" + texc + "\" new mypaper --class article --author Alice", root / "work");
    ASSERT_EQ(rc, 0);
    ASSERT_TRUE(fs::exists(root / "work" / "mypaper" / "main.tex"));
    ASSERT_TRUE(fs::exists(root / "work" / "mypaper" / "texc.toml"));
    auto maintex = read_file(root / "work" / "mypaper" / "main.tex");
    EXPECT_NE(maintex.find("Alice"), std::string::npos);

    // texc add section
    rc = run("\"" + texc + "\" add section intro", root / "work" / "mypaper");
    ASSERT_EQ(rc, 0);
    EXPECT_TRUE(fs::exists(root / "work" / "mypaper" / "sections" / "intro.tex"));

    // texc build
    rc = run("\"" + texc + "\" build", root / "work" / "mypaper");
    ASSERT_EQ(rc, 0);
    EXPECT_TRUE(fs::exists(root / "work" / "mypaper" / "build" / "main.pdf"));

    // texc stats
    rc = run("\"" + texc + "\" stats", root / "work" / "mypaper");
    ASSERT_EQ(rc, 0);

    // texc clean
    rc = run("\"" + texc + "\" clean --all", root / "work" / "mypaper");
    ASSERT_EQ(rc, 0);
    EXPECT_FALSE(fs::exists(root / "work" / "mypaper" / "build" / "main.pdf"));

    fs::remove_all(root, ec);
#endif
}
