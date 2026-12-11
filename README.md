<div align="center">

# `texc`

**A fast, extensible C++20 CLI for scaffolding, managing, and building LaTeX projects.**

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](CMakeLists.txt)
[![CMake](https://img.shields.io/badge/CMake-3.20%2B-064F8C.svg)](CMakeLists.txt)
[![Platforms](https://img.shields.io/badge/Platforms-Linux%20%7C%20macOS%20%7C%20Windows-brightgreen.svg)](.github/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

</div>

---

![texc demo](docs/demo_v1.0.gif)

---

## Why `texc`?

Writing LaTeX usually means copying old folders, manually wiring `\input{}` / `\usepackage{}` lines, cluttering directories with `.aux`/`.log`/`.toc` files, and digging through 500 lines of compiler output to find one missing brace.

`texc` gives LaTeX a modern developer workflow (like `cargo` or `git`) in a single native C++20 binary:
- **Zero-boilerplate scaffolding** with `texc new` and `texc init`
- **Safe incremental editing** (`add`, `remove`, `rename`) that keeps `main.tex` in sync
- **Smart builds** with out-of-source `build/` isolation, automatic multi-pass + `biber`/`bibtex` orchestration, and clean colorized error diagnostics
- **Extensible by design** via user templates, build hooks, and `texc-<plugin>` external commands

---

## Quick Start

```bash
# 1. Create a new project
texc new mypaper --class article --author "Alice" --sections introduction methods

# 2. Manage sections, packages, and bibliography safely
cd mypaper
texc add section results
texc add pkg amsmath
texc add bib

# 3. Compile with clean diagnostics & out-of-source build/
texc build

# 4. Inspect stats or clean temporary artifacts
texc stats
texc clean
```

---

## Command Reference

| Command | Description |
| :--- | :--- |
| `texc new <name>` | Scaffold a project (`--class`, `--sections`, `--chapters`, `--author`, `--template`, `-i`) |
| `texc init` | Initialize `texc.toml` in an existing LaTeX directory |
| `texc add <type> <target>` | Add `section`, `chapter`, `bib`, `pkg`, or `figure` and update `main.tex` |
| `texc remove <type> <name>` | Remove a `section` or `chapter` and strip its `\input`/`\include` |
| `texc rename <type> <old> <new>` | Rename a `section` or `chapter` and update references |
| `texc build` | Run hooks, compile into `build/`, auto-rerun if needed, and format diagnostics |
| `texc clean [--all]` | Remove auxiliary artifacts (`--all` also clears the output directory) |
| `texc watch [--once] [--interval-ms N]` | Watch sources and rebuild automatically on changes |
| `texc open` | Open the compiled PDF in the OS default viewer |
| `texc templates` | List built-in and custom user templates |
| `texc doctor` | Check installed TeX tools (`pdflatex`, `xelatex`, `lualatex`, `latexmk`, `biber`, `bibtex`) |
| `texc stats` | Report stripped word count, files, sections, chapters, and `TODO`/`FIXME` count |
| `texc completions <bash\|zsh\|fish>` | Generate shell autocompletion scripts |

---

## Architecture

`texc` is structured using **Pragmatic Hexagonal Architecture (Ports & Adapters)** to keep core logic independent from disk, subprocesses, and terminal I/O:

| Layer | Target | Responsibility |
| :--- | :--- | :--- |
| **Domain & App Core** | `texc_core` | Pure C++20 models, custom TOML parser, template engine, LaTeX log parser, `.tex` analyzer, and use-case services (zero OS/I/O dependencies) |
| **Ports** | `texc_core` | Minimal boundary interfaces: `IFileSystem`, `IProcessRunner`, `ITemplateSource`, `IConsole` |
| **Adapters & CLI** | `texc_adapters` | Cross-platform `std::filesystem`, POSIX/Win32 subprocess runner, disk templates, pluggable `ICommand` registry, and `texc-<cmd>` plugin routing |

Because all I/O sits behind ports, the core suite runs deterministically in-memory (`InMemoryFileSystem`, `FakeProcessRunner`) without touching disk or requiring a local LaTeX installation. See [ARCHITECTURE.md](ARCHITECTURE.md) for details.

---

## Configuration & Extensibility

### Project Config (`texc.toml`)
```toml
name = "mypaper"
doc_class = "article"
compiler = "pdflatex"
main = "main.tex"
build_dir = "build"
extra_flags = ["-shell-escape"]
pre_build = []
post_build = []
```

### Global Defaults (`~/.config/texc/config.toml`)
```toml
author = "Your Name"
compiler = "pdflatex"
doc_class = "article"
editor = "code"
```

### Custom Templates & Plugins
* **Templates:** Built-in presets (`article`, `report`, `book`, `beamer`, `letter`, `cv`). Drop custom folders into `~/.config/texc/templates/<name>/main.tex` (with optional `template.toml`) supporting `{{TITLE}}`, `{{AUTHOR}}`, `{{DATE}}`, `{{CLASS}}`, and `{{PROJECT_NAME}}`.
* **External Plugins (Git-style):** Any executable named `texc-<cmd>` in `~/.config/texc/plugins/` or `$PATH` is automatically runnable as `texc <cmd>`.

---

## Building from Source

### Requirements
* **CMake** ≥ 3.20
* **C++20 compiler** (GCC 11+, Clang 14+, Apple Clang, or MSVC 2022+)
* Internet access on first configure (fetches GoogleTest via CMake `FetchContent`)

### Linux / macOS
```bash
# Release build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# Debug build with AddressSanitizer + UndefinedBehaviorSanitizer
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DTEXC_ENABLE_SANITIZERS=ON
cmake --build build -j

# Run unit & integration tests
ctest --test-dir build --output-on-failure
```

### Windows (MSVC)
```powershell
cmake -S . -B build
cmake --build build --config Release -j 4
ctest --test-dir build -C Release --output-on-failure
```

---

## License

Licensed under the [MIT License](LICENSE).