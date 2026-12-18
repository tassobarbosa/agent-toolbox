# agent-toolbox

My personal collection of AI tools: agents and skills for the everyday dev tasks I keep repeating.

## Catalog

| Tool | Kind | Status | What it does |
|---|---|---|---|
| [`gtest-writer`](agents/gtest-writer.agent.md) | Agent | Review | Persona that runs the `gtest-unit-tests` skill with a restricted toolset and strict boundaries. |
| [`test-auditor`](agents/test-auditor.agent.md) | Agent | Review | Persona that runs the `unit-test-audit` skill: reads one test file and its class under test, writes a findings report, changes nothing else. |

## Installing

Skills and agents are plain folders/files; copy them to your project

| Scope | Destination |
|---|---|
| One repository | `<repo>/.github/agents/gtest-writer.agent.md` |
| One repository | `<repo>/.github/skills/gtest-unit-tests/` |
| One repository | `<repo>/.github/agents/test-auditor.agent.md` |
| One repository | `<repo>/.github/skills/unit-test-audit/` |

## Next steps

1. Try it on a real class of yours: "write gtests for src/Foo.h".
2. Review the generated matrix on the first run. Adjust `naming.md` / `practices.md` rather than `SKILL.md`.
3. Once you have a real-world test file, swapp it with the example — a domain-matched exemplar beats a generic one.

## Tools

### gtest-unit-tests (skill)

Triggers on requests like "write gtests for `src/Foo.h`", "generate unit tests for class Bar" or "add missing coverage for Baz".

Once the tests pass, it mutation-tests them with [Mull](https://mull.readthedocs.io) and fixes or adds tests until every surviving mutant is killed or explained. Add `no-mull` to the request to skip that stage.

```
skills/gtest-unit-tests/
├── SKILL.md                     workflow + hard rules (what the model reads first)
├── references/
│   ├── practices.md             review checklist each test must pass
│   ├── naming.md                file / fixture / test / mock naming
│   ├── corner-cases.md          boundary checklist by type
│   ├── gmock-patterns.md        mocks, matchers, actions, pitfalls
│   ├── cmake-integration.md     detect & follow the project's CMake test layout
│   └── mutation-testing.md      Mull run + survivor triage (skipped with `no-mull`)
└── templates/
    ├── ClassTest.cpp.tmpl
    └── MockInterface.h.tmpl
```

### unit-test-audit (skill)

Triggers on requests like "audit `test/FooTest.cpp`" or "review the quality of the tests for class Bar".

Audits one test file against the contract of its class under test and writes a report to `test-audit/<test file path>.md`. It is static and report-only: nothing is built or run, and no test or production file is touched. The core is language-agnostic; `gtest.md` adds the C++/GoogleTest specifics.

The audit covers twelve axes:

| Axis | Question |
|---|---|
| `ORACLE` | Do expected values come from the contract, independently of the code under test? |
| `ASSERT` | Is each check as strong as the contract? |
| `VACUOUS` | Can the test fail at all? |
| `BENT` | Was the test shaped so that the code passes? |
| `FLAKY` | Can the result change while the code stays the same (sleeps, real clocks, races)? |
| `ISOLATION` | Does each test pass alone and in any order? |
| `DUPLICATE` | Does each test add a behaviour? |
| `NEGATIVE` | Is every out-of-contract input tested for rejection? |
| `COVERAGE` | Is every promised behaviour tested? |
| `DOUBLE` | Are test doubles used as stand-ins and nothing more? |
| `MAINTAIN` | Can a reader tell from the test alone what broke? |
| `CUT` | Suspected bugs and testability problems in the class under test (reported, never fixed). |

The report has a fixed structure, so a person can read it and a tool can parse it: a findings table with stable IDs (`FLAKY-01`), severity and confidence per finding, evidence and a recommendation for each, a contract map tracing every promised behaviour to its tests, and an overall verdict (`trustworthy`, `needs work`, `unreliable`).

```
skills/unit-test-audit/
├── SKILL.md                     workflow + hard rules (what the model reads first)
├── references/
│   ├── contract.md              deriving the contract map from the class under test
│   ├── smells.md                the twelve axes and their smells, with default severities
│   ├── report.md                report fields, severity, confidence, verdict
│   └── gtest.md                 how contract sources and smells look in C++/GoogleTest
├── templates/
│   └── AuditReport.md.tmpl
└── examples/
    └── rate-limiter/            a deliberately flawed test file and its finished audit
```

To change what the auditor looks for, edit `smells.md`; to support another framework, add a sibling of `gtest.md` and point to it from phase 1 of `SKILL.md`.
