# Mutation testing

Goal: every mutant in the class under test is killed by a test, or carries a tag saying why
no test can kill it.

§1–§3 are the Mull mechanics, written against Mull 0.39 (`mull-runner --help` is the
authority on flags); §4 is tool-independent. A project that uses another mutation tool
replaces §1–§3 and keeps §4.

## 1. Check the toolchain

```sh
mull-runner --version
```

The output lists the installed compiler plugins, one per LLVM version:
`/usr/lib/mull-ir-frontend-<N> (mull 0.39.2, LLVM <N>.x.y)`. The phase needs one plugin and
the Clang of the same major version (`clang++-<N>`).

When `mull-runner`, a plugin, or the matching Clang is missing, or the project does not
build with Clang, the phase is not run. Mull ships for Linux and macOS only. Report
`not run: <what is missing>` with the install command from
<https://mull.readthedocs.io/en/latest/Installation.html>; installing a toolchain is the
user's decision.

## 2. Build the mutated tree

The plugin compiles the mutants into the binary, so they get a build tree of their own;
the sources and the phase 6 tree stay as they are.

```sh
cmake -S . -B build/mull -DBUILD_TESTING=ON \
      -DCMAKE_CXX_COMPILER=clang++-<N> \
      -DCMAKE_CXX_FLAGS="-O0 -g -grecord-command-line -fpass-plugin=<plugin path>"
```

Create `build/mull/mull.yml`, scoped to the files that define the CUT:

```yaml
mutators:
  - cxx_default   # comparisons, boundaries, arithmetic, ++ and --
  - cxx_calls     # removed void calls, replaced call results: probes the interaction tests
includePaths:     # regexes matched against each mutant's file path
  - '/src/core/Inventory\.(h|cpp)$'
```

A project `mull.yml`, when one exists, supplies the `mutators` and `ignoreMutators` instead.

Build the test target with the config exported. The plugin reads it at compile time and
the runner reads it again, so export it, as an absolute path, in every shell that builds
or runs:

```sh
export MULL_CONFIG="$PWD/build/mull/mull.yml"
cmake --build build/mull --target <ClassName>Test
```

No versioned file changes: the flags travel on the command line and the config sits in the
build tree, so `cmake-integration.md` §4 still holds.

## 3. Run and read the result

```sh
mull-runner --allow-surviving --no-cache build/mull/test/<ClassName>Test
```

- `--allow-surviving`: survivors are findings, so the exit status says only whether the
  run itself worked.
- `--no-cache`: every run measures every mutant again, so the score belongs to the test
  file as it now stands.
- Arguments for the test binary follow `--`. A single-target project selects the class:
  `-- --gtest_filter='*<ClassName>*'`.
- The baseline must be green: Mull stops with `[error] Original test failed` when a test
  fails on the unmutated code. Exclude every `SUSPECTED BUG` test from the run:
  `-- --gtest_filter='-<Suite>.<Test>:<Suite>.<Test>'` (gtest reads the filter as
  `<include>-<exclude>:<exclude>`, so both selections fit in one flag).

```
[info] Survived mutants (1/23):
/work/src/core/Inventory.cpp:41:22: warning: Survived: Replaced >= with > [cxx_ge_to_gt]
[info] Mutation score: 95%
```

Each `Survived` line is one survivor: its location, the planted fault, the mutator id.

`No mutants found` measured nothing, though it exits 0 and prints an "infinitely high"
score: the plugin never saw the CUT. Check that plugin and compiler share a major version,
that `MULL_CONFIG` was exported for the build, and that an `includePaths` regex matches
the CUT's path. If the run still finds none, report `not run: no mutants generated`.

After a round of test changes, pass phase 6 in its own tree first, then rebuild the
`build/mull` target and run again.

## 4. Triage survivors

The survivor says where to look; the contract says what to expect. For each one, name the
behaviour of the contract that the planted fault would break, then:

| The planted fault… | Action |
|---|---|
| breaks a behaviour no matrix bullet names | Add the bullet, then its test |
| breaks a behaviour a test already exercises | Fix that test's assertion: typically a `_` where the contract specifies the value, an unchecked state after the act, or a boundary probed from one side |
| breaks a behaviour whose contract-derived test fails on the unmutated code | That test is a phase 6 `SUSPECTED BUG`; tag `suspected bug: <test name>` |
| changes behaviour the contract leaves open (message wording, iteration order, which of two errors wins) | Tag `unspecified: <what the contract omits>` and list it with the contract ambiguities |
| changes nothing observable through the public API (`<` against `!=` in a loop bound, a redundant guard) | Tag `equivalent: <why no input tells them apart>` |
| sits on a path that only a production-code change can reach | Tag `untestable: <reason>` |
| sits in a method outside the requested focus | Tag `out of scope`; the report gives these as one count |

A tag is earned by looking for the input that tells mutant from original: when one exists
and the contract defines its result, that input is a test. Every test written here takes
its expected value from the contract, exactly like the tests of phase 4.

Tags live in the report. Mull's `// mull-ignore` annotations would edit production source,
which hard rule 1 forbids.
