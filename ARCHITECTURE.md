# Architecture

`texc` uses a pragmatic hexagonal architecture. The goal is to keep LaTeX project rules and use-case logic independent from filesystem, process execution, terminal I/O, and command-line parsing.

## Layers

### Domain (`include/texc/domain`, `src/domain`)

The domain layer contains pure or near-pure types and logic:

- `ProjectConfig` and document class helpers.
- `Diagnostic` / severity model for build output.
- `TomlParser` / serializer for the supported TOML subset.
- `TemplateEngine` for placeholder rendering.
- `LogParser` for LaTeX/biber/bibtex diagnostics and rerun hints.
- `TexAnalyzer` for main-file detection and lightweight structure operations.

This layer has no dependencies on adapter headers, `std::filesystem`, `<iostream>`, or OS process APIs.

### Ports (`include/texc/ports`)

Ports define the small interfaces required by use cases:

- `IFileSystem` for file and directory operations.
- `IProcessRunner` for launching external tools.
- `ITemplateSource` for built-in and user template lookup.
- `IConsole` for interactive input/output.

Tests provide in-memory/fake implementations so services can be exercised without touching disk or invoking TeX.

### Application (`include/texc/app`, `src/app`)

Application services implement use cases by coordinating domain logic and ports:

- `CreateProjectService` / `InitProjectService`
- `AddComponentService` / `RemoveComponentService` / `RenameComponentService`
- `BuildProjectService` / `CleanProjectService` / `WatchProjectService`
- `DoctorService` / `StatsService` / `OpenPdfService`

`BuildProjectService` is responsible for reading `texc.toml`, running hooks, invoking the configured compiler, deciding reruns/bibliography passes, and converting process output into diagnostics.

### Adapters (`include/texc/adapters`, `src/adapters`)

Outbound adapters implement ports with real system behavior:

- `LocalFileSystem` (`std::filesystem`)
- `SubprocessRunner` (native process launch)
- `TerminalConsole` (stdin/stdout/stderr)
- `DiskTemplateSource` (embedded built-ins + user template directory)

Inbound CLI adapters parse arguments and map commands to services:

- `CommandRegistry` and `CliApp` (dynamic help/version/dispatch and external plugin fallback)
- Command classes (`new`, `init`, `add`, `remove`, `rename`, `build`, `clean`, `watch`, `open`, `templates`, `doctor`, `stats`, `completions`)

## Composition Root

`src/main.cpp` is the only composition root. It wires concrete adapters, loads global config (`~/.config/texc/config.toml`), resolves template/plugin directories, constructs services, registers commands, and passes process arguments to `CliApp`.

## Dependency Rules

- `texc_core` contains domain + ports + application code only.
- `texc_adapters` depends on `texc_core` and may use platform/stdlib integration.
- `texc` (executable) depends on adapters/core and performs wiring only.
- `texc_tests` links core and adapters and uses GoogleTest.

The intended dependency direction is:

```text
CLI/adapters -> application services -> ports/domain
                    ^
                implementations
```

## Testing Strategy

- Unit tests use in-memory fakes (`InMemoryFileSystem`, `FakeProcessRunner`, `FakeTemplateSource`, `FakeConsole`) and do not require a TeX installation.
- Integration tests cover real adapter behavior (`LocalFileSystem`, `SubprocessRunner`) in isolated temporary directories.
- An end-to-end CLI test runs the built `texc` binary with a fake `pdflatex` on `PATH` and an isolated `HOME` to verify the command flow.

## Extensibility

New built-in commands are added by implementing `ICommand`, registering the command in `main.cpp`, and backing it with an application service when behavior belongs in core. External commands can be added without recompiling by placing a `texc-<name>` executable in `~/.config/texc/plugins/` or on `$PATH`.
