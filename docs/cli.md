# Command reference

[Documentation index](README.md) · [Usage examples](usage.md)

## Table of contents

- [Command syntax](#command-syntax)
- [Commands](#commands)
- [Build options](#build-options)
- [Directory and target selection](#directory-and-target-selection)
- [Help and diagnostics](#help-and-diagnostics)

## Command syntax

```text
bspm <command> [arguments] [options]
```

Angle brackets indicate a required value; square brackets indicate an optional
argument. Supply option values as separate arguments, for example `--jobs 4`.
Quote paths or constraints containing spaces.

## Commands

| Command | Purpose |
| --- | --- |
| `bspm init [dir] [--project]` | Create a folder project, or a configured project with an `app` target |
| `bspm build [dir\|target\|all] [options]` | Compile and link the selected target and its dependencies |
| `bspm run [dir\|target] [-v]` | Run an already-built executable |
| `bspm test [target] [-C <project-dir>] [options]` | Build and run [test executables](projects.md#run-tests) |
| `bspm clean [dir\|target\|all] [-v]` | Remove all compiler and mode profiles for each selected target |
| `bspm graph [dir\|target\|all] [options]` | Print discovered targets, sources, modules, and imports |
| `bspm compile-commands [dir\|target\|all] [options]` | Write `compile_commands.json` without compiling |
| `bspm doctor [-c <compiler>] [-v]` | Check compiler and archive tools. Add `-v` for the compiler version and [module checks](usage.md#troubleshoot-compiler-errors). |
| `bspm resolve [dir\|-C <project-dir>] [--registry <local-path>] [--locked]` | [Inspect dependency selections](packages.md#inspect-a-solution-without-installing) without fetching sources or writing files |
| `bspm lock [dir\|-C <project-dir>] [--registry <local-path>] [--check\|--migrate\|--update]` | [Create, verify, migrate or refresh a lock](packages.md#verify-and-migrate-a-lockfile) using a local registry |
| `bspm install [dir\|-C <dir>] [--registry <path>] [--source-dir <path>] [--locked] [--offline] [--prebuild] [-c <compiler>] [--debug\|--release] [-v]` | [Restore or prebuild packages](packages.md#install-and-lock-dependencies) for the selected profile |
| `bspm update [package] [-C <project-dir>]` | Refresh all dependencies or one package's dependency closure |
| `bspm add <package> [constraint] [-C <project-dir>]` | Add a direct requirement and resolve its dependencies |
| `bspm remove <package> [-C <project-dir>]` | Remove a direct requirement and prune unreachable packages |
| `bspm search [query] [-C <project-dir>]` | Search package names in the selected registry |
| `bspm info <package> [-C <project-dir>]` | Show available versions and package metadata |
| `bspm outdated [-C <project-dir>]` | Compare locked, compatible, and latest stable versions |
| `bspm publish [dir\|-C <dir>] --registry <path> --source <https-url> --source-revision <commit> [--source-dir <path>] [--baseline] [--dry-run]` | [Publish a new version locally](registries.md#publish-a-version) from a pinned Git tree |
| `bspm package validate [package-dir\|bspm.package]` | Validate a registry package version and its dependencies |
| `bspm registry validate [registry-dir]` | Validate a registry, its baselines, and all package versions |
| `bspm help [command]` | Show general or command-specific help |
| `bspm version` | Show the bspm version |

`graph` and `compile-commands` accept the build options below. `run` and
`clean` accept `-v`, but do not accept build flags or `--project`. `init` also
accepts `-v`. Validation paths default to the current directory.

`test` accepts `-c <compiler>`, `--debug`, `--release`, `-j <count>` or
`--jobs <count>`, `--locked`, `--offline` and `-v`. Set `--test` on the
executable's `target` line in `bspm.build`.

Package workflows are covered in [using packages](packages.md); validation
is covered in [registry authoring](registries.md#validate-packages-and-registries).

## Build options

| Option | Meaning |
| --- | --- |
| `-c <compiler>` | Select `g++` (default), `clang++`, or `msvc` |
| `-o <name>`, `--output <name>` | Set the output filename |
| `--bin` | Build an executable (default) |
| `--lib` | Build a static library |
| `--shared` | Build a shared library |
| `--debug` | Enable debug flags (default) |
| `--release` | Enable optimization and define `NDEBUG` |
| `-j <count>`, `--jobs <count>` | Set the positive compilation job count (default: `1`) |
| `--dry-run` | Print compile and link commands without executing them |
| `--locked` | Require a valid existing `bspm.lock` before restoring dependencies. Also supported by `graph` and `compile-commands`. |
| `--offline` | Use local package inputs only. Combine with `--locked` to also forbid creating a lock. |
| `--explain` | Print the discovered graph before building |
| `--project` | Interpret the directory argument as a root containing a non-empty `bspm.build` |
| `--cxxflag <flag>`, `--compile-flag <flag>` | Add a private compiler flag |
| `--ldflag <flag>`, `--link-flag <flag>` | Add a private linker flag |
| `--public-compile-flag <flag>` | Compile this target and its dependents with the flag |
| `--public-link-flag <flag>` | Pass the flag to this target's link step and dependent link steps |
| `--define <name[=value]>...` | Add preprocessor definitions |
| `--include <dir>...` | Add include directories |
| `--public-include <dir>...` | Add include directories and export them to dependents |
| `--source <path>...` | Restrict discovery to the listed files and directories |
| `--exclude <path>...` | Exclude files and directories from discovery |
| `-v` | Print commands during the build |

An ellipsis means one or more values. A list ends at the next argument
starting with `-` or at the end of the command. Repeated lists accumulate
in order. Quote paths containing spaces. Raw compiler and linker options
still take a single argument, which can itself start with `-`.
The separate `publish --source` option takes one repository URL.

Compiler aliases are `gcc` for `g++`, `clang` for `clang++`, and `cl` or
`cl.exe` for `msvc`. Compiler selection takes one of these names, not an
arbitrary executable path. Repeat each flag option as needed. Use flags
appropriate for the selected toolchain. See [public build flags](projects.md#public-build-flags)
for target scope and static library behavior.

Without an explicit output name, a plain executable target uses `a.exe` on
Windows or `a.out` on Unix-like systems. See
[output naming](usage.md#build-executables-and-libraries) for library names and
names supplied with `-o`.

Use `--depends <target>...` on a target line in `bspm.build` or `bspm.recipe`.
See [target dependencies](projects.md#target-dependencies).

For host-specific system libraries and private definitions, use
[`--public-link-lib` and `--platform-define`](projects.md#platform-specific-linking)
on a `target` line.

## Directory and target selection

| Context | Example | Selection |
| --- | --- | --- |
| Plain folder | `bspm build` | Current folder |
| Explicit folder | `bspm build examples/nested-sources` | That folder's sources |
| Configured project root | `bspm build` | Default target and its dependencies |
| Configured project root | `bspm build app` | Named `app` target and its dependencies |
| Configured project root | `bspm build all` | Every configured target |
| Outside a configured project | `bspm build examples/project-config --project` | That project's default target and its dependencies |
| Package command | `bspm install -C examples/simple` | Dependencies of the specified project |

`--project` works with `build`, `graph`, and `compile-commands`. It selects the
project's default target. Change into the project root to select a named
target or `all`, or to use configured targets with `run` and `clean`:

```console
cd examples/project-config
bspm build all
bspm graph app
bspm compile-commands all
bspm run app
bspm clean all
```

`test` and the package commands listed above support `-C`.
A folder with `bspm.manifest` and no `bspm.build` is treated as an
[implicit package-consuming application](packages.md#add-a-package-to-a-folder-project).

## Help and diagnostics

```console
bspm help
bspm help build
bspm help graph
bspm help compile-commands
bspm help install
bspm help package
bspm help registry
bspm doctor -c g++ -v
bspm version
```

Running `bspm` without a command also prints the general help.
