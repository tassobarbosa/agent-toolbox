# Report rules

The report's structure (sections, their order, table columns) is
`templates/AuditReport.md.tmpl`, and it is fixed: tools parse the report by its headings
and columns. This file defines what goes in the cells.

## Header and summary

- **Tests audited**: the number of test cases, each parameterised row counted once.
- **Findings**: counts by severity, `CUT` findings included.
- **Summary**: two to four sentences: what the tests can be trusted for, what they cannot,
  and the first thing to fix.

## Findings table

One row per finding, ordered by severity (`critical` first), then confidence (`high`
first), then axis in the order of `smells.md`, then number.

| Column | Content |
|---|---|
| ID | `<AXIS>-<nn>`, numbered within the axis in order of location: `FLAKY-01` |
| Severity, Confidence | one level each, from the tables below |
| Axis, Smell | the axis code and the smell name from `smells.md`, verbatim |
| Test | the test case as the framework reports it; several separated by `, `; `-` when the finding concerns an absent test or the CUT |
| Location | `path:line` from the repository root, first line showing the defect; for an absent test, the declaration of the CUT member |
| Finding | one sentence naming the behaviour at stake and what is wrong |

## Details

One `### <ID>` section per finding, in the order of the table:

- **Evidence**: the shortest fragment of code that proves the point, quoted with its line
  numbers: test code for a smell in a test, CUT code for a `CUT` finding. For an absent
  test, what the file exercises instead: the arguments and states its tests do use.
- **Contract**: the statement the evidence is measured against, quoted from the CUT with
  `path:line`, and the map rows concerned.
- **Risk**: the fault that would pass unnoticed, as a concrete mutant where one exists, or
  the way the test misleads. The reason for a severity off its default goes here.
- **Recommendation**: the change to make, addressed to whoever fixes it: which test,
  which check, which value from which contract statement. An instruction in prose, with at
  most an inline expression; the code is the fixer's to write. For a `contract-gap`, the
  question the owner has to answer.
- **Confirm**: present when confidence is below `high`: the run, experiment, or question
  to the owner that settles it.

## Severity

| Level | Meaning |
|---|---|
| `critical` | false confidence: the test passes whether or not the behaviour it names works, or it pins behaviour the contract forbids |
| `major` | a real defect can slip through, or the result can change from run to run |
| `minor` | costs maintenance: the tests still catch faults |
| `info` | nothing to change in the test file: recorded for the owner |

A finding starts at its smell's default. Move it one level only for a reason stated in
**Risk**: up when the smell sits on a test's only check, so that the test can no longer
fail; down when another test, itself free of `critical` and `major` findings, already
catches the same fault.

## Confidence

| Level | Meaning |
|---|---|
| `high` | the quoted code and a `documented` or `enforced` contract statement prove it by reading alone |
| `medium` | it rests on an `inferred` row, or on one stated assumption about code outside the files read |
| `low` | a source of trouble that only a run or the owner can confirm |

A finding that groups several rows takes the confidence of its best-supported row and
names the rows resting on less.

## Verdict

`CUT` findings stay out of the verdict: what the tests do about them is rated on the other
axes.

| Verdict | When |
|---|---|
| `unreliable` | at least one `critical` finding of `high` or `medium` confidence |
| `needs work` | otherwise, at least one `critical` or `major` finding |
| `trustworthy` | `minor` and `info` findings only, or none |

## Axes, contract map, unmapped tests

- **Axes**: all twelve, in the order of `smells.md`. Result is `findings`, `clean`, or
  `not assessed: <reason>`.
- **Contract map**: every row built in phase 2, with the columns and statuses of
  `contract.md`. `Tests` lists the test cases aimed at the row; `Findings` lists the IDs
  touching it.
- **Unmapped tests**: every test case aimed at no row, with the reason: the act is on
  something other than the CUT, or the behaviour is none the contract promises.

A cell with nothing to list holds `-`. A table with no rows keeps its header.
