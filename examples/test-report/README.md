# Test report

Summarize a JSON test run and list failed or slow cases. The project
is self-contained. You can copy this directory anywhere with its
`bspm.manifest`, `bspm.build`, `bspm.lock` and source files.

## Try the sample

For BSPM 0.2.0, use the [released example](https://github.com/m1nuz/bspm/tree/0.2.0/examples/test-report).
For this checkout, [build BSPM from source](../../README.md#build-from-source).
Keep the included lockfile to restore the three packages from the
[updated registry](https://github.com/m1nuz/bspm-registry/tree/892929bd919af8239c699d958a3ffacb62c90eea).

Put BSPM on your `PATH`. Use a C++23 compiler
with named module support, such as GCC 15, Clang 21 or MSVC 19.44.
Run the following commands from this directory.

```sh
bspm install --locked
bspm build --locked --offline
bspm run
bspm test --locked --offline
```

The first command uses Git to restore the pinned sources. Subsequent
commands work offline. With the included `results.json`, the app prints

```text
checkout: 3 passed, 0 failed, 1 slow, 42 ms total
  SLOW  place order (25 ms)
```

To select a compiler, add `-c g++`, `-c clang++` or `-c msvc` to both
`build` and `test`. Use a Visual Studio developer shell for MSVC.

## Supply your own results

Edit `results.json` or pass a file path to the executable. For example,
after building with GCC in debug mode, run
`./app/build/gcc-debug/test-report my-results.json` on Linux or
`.\app\build\gcc-debug\test-report.exe my-results.json` on Windows.

Use the same structure as [the sample](results.json). The input is a
custom JSON format. It is independent of the text printed by `bspm test`.

- `suite` and each test's `name` are nonempty, single-line strings.
- `tests` is a nonempty array. Each test has a Boolean `passed` value.
- `slow_ms` and each duration `ms` are unsigned 32-bit integers.
  A duration equal to the threshold counts as slow. Total time is the
  sum of the durations, even for tests that ran in parallel.
- A slow failure counts toward both totals and appears once as `FAIL`.

The executable exits with 0 for a passing suite, 1 for a suite with
failures and 2 for invalid arguments, unreadable files or invalid input.

## Explore the build

`bspm graph all --locked --offline` shows the two local static libraries,
the application and two tests. The `stats` target exports the
`report.stats` module. The `report` library imports it, parses JSON with
nlohmann-json and formats the summary with fmt. The app logs that text
through spdlog, which shares the same pinned fmt.

```sh
bspm test stats-tests --locked --offline
bspm test report-tests --locked --offline
bspm build --locked --offline -v
```

The first test checks the threshold and totals. The second uses in-memory
JSON for passing, failing and invalid runs, so editing the sample does not
change the tests. After the initial build, an unchanged build should
report up-to-date outputs. Change the comparison in `stats/stats.cppm`
from `>=` to `>` in a temporary copy to see the threshold test fail
after BSPM rebuilds the importer.
