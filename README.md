# texc

[![CI](https://github.com/hicham/texc/actions/workflows/ci.yml/badge.svg)](https://github.com/hicham/texc/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](CMakeLists.txt)
[![CMake](https://img.shields.io/badge/CMake-3.20%2B-064F8C.svg)](CMakeLists.txt)
`texc` is a C++20 command-line tool for creating, organizing, and building LaTeX projects. Version 1.0.0 provides project scaffolding, component management, build orchestration, diagnostics parsing, template management, and environment checks through a small pragmatic hexagonal architecture.

## Demo

![texc demo](docs/demo.gif)

## Features

- Project creation and initialization:
  - `texc new <name>` creates a project directory with `main.tex`, `texc.toml`, `sections/`, `chapters/`, `assets/`, `build/`, and `.gitignore`.
  - `texc init` creates a `texc.toml` in an existing LaTeX directory and infers the main `.tex` file.
- Component management:
  - `texc add section <name>` / `texc add chapter <name>` creates a file and inserts an include into the main document.
  - `texc add bib` creates `references.bib` and wires bibliography configuration.
  - `texc add pkg <name>` adds a `\usepackage{...}` line.
  - `texc add figure <path>` inserts a figure snippet.
  - `texc remove section|chapter <name>` and `texc rename section|chapter <old> <new>` update files and references.
- Build and maintenance:
  - `texc build` loads `texc.toml`, runs optional pre/post hooks, creates the build directory, invokes the configured compiler, performs multi-pass/bibliography reruns when needed, and prints parsed diagnostics.
  - `texc clean` removes common LaTeX auxiliary files; `--all` also removes the build directory contents.
  - `texc watch [--once] [--interval-ms N]` polls project sources and rebuilds on changes.
  - `texc open` opens the built PDF with the platform default viewer.
- Tooling and inspection:
  - `texc templates` lists built-in and user templates.
  - `texc doctor` checks for common TeX tools (`pdflatex`, `xelatex`, `lualatex`, `latexmk`, `biber`, `bibtex`).
  - `texc stats` reports word/section/chapter/file/TODO counts.
  - `texc completions <bash|zsh|fish>` prints shell completion scripts.
- Extensibility:
  - Unknown commands fall back to external executables named `texc-<command>` from `~/.config/texc/plugins/` or `$PATH`.

## Build

Requirements:

- CMake 3.20 or newer
- A C++20 compiler (GCC/Clang/MSVC)
- Internet access on first configure to fetch GoogleTest via CMake `FetchContent`

Configure and build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Debug build with sanitizers (GCC/Clang):

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DTEXC_ENABLE_SANITIZERS=ON
cmake --build build -j
```

The sanitizer option enables AddressSanitizer and UndefinedBehaviorSanitizer with `-fsanitize=address,undefined -fno-omit-frame-pointer`.

## Test

Run the full test suite with CTest:

```bash
ctest --test-dir build --output-on-failure
```

The default test binary includes unit tests (domain, ports fakes, application services, CLI commands) and integration tests (local filesystem, subprocess runner, and end-to-end CLI flow in an isolated temporary directory).

## Run

Show CLI help:

```bash
./build/texc --help
```

Create and build a project:

```bash
./build/texc new mypaper --class article --author "Alice"
cd mypaper
../build/texc add section introduction
../build/texc build
```

## Configuration

Global defaults are read from:

```text
~/.config/texc/config.toml
```

Supported keys:

```toml
author = "Your Name"
compiler = "pdflatex"
doc_class = "article"
editor = "code"
```

Project configuration is stored in `texc.toml`:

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

## Templates

Built-in templates: `article`, `report`, `book`, `beamer`, `letter`, `cv`.

User templates are discovered from:

```text
~/.config/texc/templates/<name>/main.tex
```

An optional `template.toml` may provide `description`. User templates with the same name override built-ins.

Template placeholders:

- `{{TITLE}}`
- `{{AUTHOR}}`
- `{{DATE}}`
- `{{CLASS}}`
- `{{PROJECT_NAME}}`

## Project Layout

```text
include/texc/        Public headers (domain, ports, app, adapters)
src/domain/          Core domain logic and parsers
src/app/             Application services / use cases
src/adapters/        Outbound adapters and inbound CLI
tests/unit/          Unit tests with in-memory fakes
tests/integration/   Adapter and end-to-end CLI tests
```

See `ARCHITECTURE.md` for design details.
## License

This project is licensed under the MIT License. See [LICENSE](LICENSE) for details.

