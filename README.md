# agent-toolbox

My personal collection of AI tools: agents and skills for the everyday dev tasks I keep repeating.

## Catalog

| Tool | Kind | Status | What it does |
|---|---|---|---|
| [`gtest-writer`](agents/gtest-writer.agent.md) | Agent | Review | Persona that runs the `gtest-unit-tests` skill with a restricted toolset and strict boundaries. |

## Installing

Skills and agents are plain folders/files; copy them to your project

| Scope | Destination |
|---|---|
| One repository | `<repo>/.github/agents/gtest-writer.agent.md` |
| One repository | `<repo>/.github/skills/gtest-unit-tests/` |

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
