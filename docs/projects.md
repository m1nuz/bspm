# Project configuration

[Documentation index](README.md) · [Command reference](cli.md)

## Table of contents

- [Create a configured project](#create-a-configured-project)
- [Define targets](#define-targets)
- [Select targets](#select-targets)
- [Run tests](#run-tests)
- [Share a source folder](#share-a-source-folder)
- [Configuration syntax](#configuration-syntax)
- [Target dependencies](#target-dependencies)
- [Header-only targets](#header-only-targets)
- [Public include directories](#public-include-directories)
- [Public build flags](#public-build-flags)
- [Platform-specific linking](#platform-specific-linking)

## Create a configured project

Configuration is optional. Build a folder directly when it contains one
target. Add a non-empty `bspm.build` file when you want named targets, shared
options, or dependencies between several folders.

```console
bspm init hello-project --project
```

The generated layout is:

```text
hello-project/
├── .gitignore
├── bspm.build
├── bspm.manifest
└── app/
    └── main.cpp
```

`bspm.build` defines `app` as the default executable target. The generated
`bspm.manifest` declares `package hello-project` and `version 0.1.0`.
BSPM creates `bspm.lock` after resolving dependencies.

## Define targets

For an application using a static library and a shared library, arrange the
sources like the [project-config example](../examples/project-config):

```text
demo/
├── bspm.build
├── app/
│   └── main.cpp
└── libs/
    ├── math/
    │   └── math.cppm
    └── greeting/
        └── greeting.cppm
```

Define each folder target in `bspm.build`:

```text
project demo
default app
common --define DEMO_TRACE=1

target math libs/math --lib -o math
target greeting libs/greeting --shared -o greeting
target app app --bin -o demo --depends math greeting
```

Target paths are relative to the project root. Include paths and source or
exclude filters are relative to the individual target root.

## Select targets

Run these commands from the directory containing `bspm.build`:

```console
bspm build
bspm build app
bspm build all
bspm graph all
bspm compile-commands all
bspm run
bspm run app
bspm clean app
bspm clean all
```

Bare `build`, `run`, and `clean` select the default target. `build app` also
builds its dependencies. `clean app` removes only that target's profiles.
Use `clean all` to clean every configured target.

From outside the project, select its default target with `--project`:

```console
bspm build examples/project-config --project
bspm graph examples/project-config --project
bspm compile-commands examples/project-config --project
```

For `run`, `clean`, a named target, or `all`, change into the project root.
Passing a directory to `build` without `--project` treats it as a folder
target rather than loading that directory's target configuration.

## Run tests

Mark each test executable with `--test` in `bspm.build`. Any framework
that returns zero on success and a nonzero status on failure works.
The [arithmetic example](../examples/tests) uses a plain `main` function.

```text
project arithmetic
default math

target math lib --lib -o math --public-include .
target math-tests tests --test --depends math
```

From the BSPM checkout, try these commands with BSPM 0.2.0 or later.

```console
bspm test -C examples/tests
cd examples/tests
bspm test math-tests
bspm test --release
```

With no name, BSPM selects every local test in declaration order, regardless
of the default target. Passing one name selects just that test. BSPM builds
the selection and its dependencies before launching any tests. A build
failure stops the run. Tests run one at a time from the project root.
`-j` controls parallel compilation.

BSPM prints each failing executable and its exit code, continues with
the remaining tests, and reports totals. The command returns 1 on any
failure, including an empty selection or an unknown or unmarked target.
Use `--locked --offline` after installing packages to test without
network access. See the [command reference](cli.md#commands) for options.

## Share a source folder

Two programs can use the same folder and keep the default executable name.
Use `--source` to select each program's entry point.

```text
project demo
default second
target first app --bin --source first.cpp
target second app --bin --source second.cpp
```

With GCC in debug mode, the two programs go in
`app/build/target-first/gcc-debug/` and `app/build/target-second/gcc-debug/`.
After `bspm build all`, you can run `bspm clean first` and still launch
`second` with `bspm run`. Use target names here. Passing the folder path
to `bspm clean app` cleans the entire folder's `build/` tree.

Run `bspm graph all` to see the exact directories. BSPM encodes uppercase
letters and special characters in target directory names. Keep `-o` paths
inside the profile directory. Rebuild after adding a second target to a
folder or upgrading a project that already shared one. Check any scripts
or generators that use the old profile paths.

## Configuration syntax

| Directive | Meaning |
| --- | --- |
| `project <name>` | Name the project |
| `default <target>` | Choose the default target |
| `common [options]` | Apply shared build options to every target |
| `target <name> <path> [options]` | Define a named folder target |

A single-target recipe automatically uses that target as its default if
`default` is omitted. A project with multiple targets needs an explicit
default for commands that do not name a target.

Options are applied in this order: `common`, target-specific options, then
CLI options. Later scalar choices, such as compiler or build mode, override
earlier ones. Repeated private and public flags, `--define`, `--include`,
`--public-include`, `--source`, and `--exclude` options accumulate.

Use the [build flags](cli.md#build-options) in `common` and `target` lines.
Options that take lists accept one or more values in order. On a target,
`--depends math greeting` has the same effect as `--depends math --depends greeting`.
A list ends at the next option or the end of the directive.

Use double quotes around values containing spaces. A `#` starts a comment
when it begins a token. A package revision such as `12.2.0#1` remains part
of its token. A trailing `\` continues a directive on the next line.

```text
# A target with a source filter and a path containing spaces.
target codegen "tools/code gen" --bin -o codegen \
    --source src "shared code" \
    --exclude src/generated src/tests \
    --include include
```

These continuations are configuration-file syntax. CLI examples use single
lines so they can be used across shells.

## Target dependencies

`--depends` builds dependencies first, makes their module artifacts available
to the consumer, and adds library outputs to the consumer's link step:

```text
target app app --bin -o demo --depends math greeting
```

Registry packages use namespaced targets, or the shorter `@package` form to
select a package's default target:

```text
target app app --bin -o demo --depends @fmt
```

Declare the package in `bspm.manifest` as well. See [using packages](packages.md)
for a complete consumer example.

## Header-only targets

Use `--header-only` on a `target` line in a project or package recipe.
For a header at `libs/config/include/config.hpp`, the app can write
`#include <config.hpp>` with this configuration.

```text
default app
target config libs/config --header-only --public-include include
target app app --bin --depends config
```

Supply at least one existing `--public-include` directory. Include paths,
public compile flags and public link flags reach indirect consumers too.
Dependencies still build in order. BSPM skips source discovery for the
header-only target, so examples and tests in its source tree stay out of
the build. Only consumers appear in the compilation database.

The target owns no output. Omit `--bin`, `--lib`, `--shared`, `-o`,
`--source` and `--exclude`. Cleaning it leaves files alone and running it
reports an error. The option is unavailable on the command line and in
`common` directives.

## Public include directories

`--include` adds a directory to the current target.
`--public-include` adds it to the target and exports it transitively to
targets that depend on it:

```text
target math libs/math --lib -o math --public-include include
target app app --bin -o demo --depends math
```

Here both targets receive `libs/math/include` on their include path. An
application depending on another library that depends on `math` also receives
that path.

## Public build flags

Declare a flag on a target line when only that target needs it. Use a
public flag when consumers need the same setting. For example, on a
platform where GCC or Clang uses `-pthread`, a library can export both
a header definition and a link requirement.

```text
project example
default app
target api api --lib -o api --compile-flag -DBUILDING_API --public-compile-flag -DAPI_LEVEL=2 --public-link-flag -pthread
target adapter adapter --lib -o adapter --depends api
target app app --bin -o demo --depends adapter
```

All three targets compile with `API_LEVEL=2`. Only `api` sees
`BUILDING_API`. The final executable links with `-pthread`. Static
archives receive no linker flags. A shared library uses its own private
and public link flags and passes its public flags on to dependents.

`--compile-flag` and `--link-flag` are aliases for `--cxxflag` and
`--ldflag`. Settings in `common` or on a project build command apply
to each target the invocation builds. BSPM keeps the first occurrence
of identical inherited flags. It leaves conflicting definitions to
the compiler. Use `--public-include` for a path relative to the provider.

## Platform-specific linking

When a static library needs different system libraries on each host,
declare them on its `target` line in `bspm.build` or a registry recipe.

```text
default app
target window src --lib -o window \
    --platform-define windows WIN32_LEAN_AND_MEAN \
    --platform-define linux USE_X11=1 \
    --public-link-lib windows user32 gdi32 \
    --public-link-lib linux X11
target app app --depends window
```

Both options take a host name (`windows` or `linux`) followed by one or more
values. Repeat the option to change hosts. BSPM checks both branches and
uses the one matching the OS running BSPM. Neither applies on other
hosts. These options are restricted to target declarations.

- `--platform-define` takes `NAME` or `NAME=value`. It affects only
  compilation of the declaring target.
- `--public-link-lib` takes bare library names. BSPM passes
  `user32.lib` to MSVC or `-luser32` to GCC and Clang on Windows.
  The Linux example links with `-lX11`. Dependents inherit the names
  through intermediate libraries. Static archive commands receive
  no system libraries.

Install the platform's development files before building. See the
[raylib example](packages.md#link-raylib) for a desktop package.
