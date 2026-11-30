# actions-long-line-hang

A step that prints one long line never finishes on GitHub-hosted runners, on
Linux and Windows alike. Its `timeout-minutes` never fires, the step stays "in
progress" for good, and the job keeps no log. This repository started out
suspecting a crash on Windows; the crash turned out to be harmless, and the long
line was the cause.

The runner checks every output line against its secret-masking patterns, and
one of them takes time quadratic in the line's length:
[actions/runner#4798](https://github.com/actions/runner/issues/4798), the root
cause of [actions/runner#1031](https://github.com/actions/runner/issues/1031).

## One long line: [`long-line-foreground.yml`](.github/workflows/long-line-foreground.yml)

`head -c <size> /dev/zero | tr '\0' a` in a `run:` step with
`timeout-minutes: 1`, in a job with `timeout-minutes: 6` and
`cancel-timeout-minutes: 1`.

| Line          | `ubuntu-latest`             | `windows-latest`            |
| ------------- | --------------------------- | --------------------------- |
| 1,048,575 B   | hangs; job cancelled at 7 m | hangs; job cancelled at 7 m |
| 1,048,576 B   | hangs; job cancelled at 7 m | hangs; job cancelled at 7 m |

In all four jobs:

- the step's 1-minute limit never fires;
- the next step never runs;
- only the job limit plus the cancel timeout ends the job;
- the step stays "in progress" in the UI after the job is cancelled;
- no log is stored: the logs API answers `BlobNotFound`.

[Run 46441713978](https://github.com/kjanat/actions-long-line-hang/actions/runs/46441713978)

## In a background step: [`long-line.yml`](.github/workflows/long-line.yml)

The same line from a `background: true` step, followed by a 30-second step, a
`cancel:` of the background step, and `wait-all:`.

| Line     | `ubuntu-latest`               | `windows-latest`              |
| -------- | ----------------------------- | ----------------------------- |
| 64 KiB   | prints and finishes in ~5–8 s | prints and finishes in ~5 s   |
| 1 MiB    | never prints the line         | never prints the line         |

With 1 MiB, the `cancel:` lets the job finish and keep its log, but the
background step itself stays "in progress".

[Run 46441330929](https://github.com/kjanat/actions-long-line-hang/actions/runs/46441330929)

## The crash: [`repro.yml`](.github/workflows/repro.yml)

[`crash.c`](crash.c) calls `setvbuf(stdout, NULL, _IOLBF, 0)`, which Microsoft's C runtime
rejects as an invalid parameter; its release build then ends the process at
once. Built with clang for the static C runtime and run 5 times from Git Bash,
both directly and through `env -i`, on `windows-latest` and `windows-11-arm`,
with Windows Error Reporting as shipped and turned off.

All 40 runs ended at once with exit status 127, which is how Git Bash reports
the crash. Nothing was left running, and no crash reports were written. A crash
alone does not hang a step.

[Run 46438681227](https://github.com/kjanat/actions-long-line-hang/actions/runs/46438681227)

## How it came up

[envctl](https://github.com/kjanat/envctl)'s Windows test suite crashed on every filter case through this
`setvbuf` call in [`src/filter.c`](https://github.com/kjanat/envctl/blob/master/src/filter.c). Its test harness,
[`tests/run.sh`](https://github.com/kjanat/envctl/blob/master/tests/run.sh), prints the first lines of each
failed case's diff, and one fixture,
[`tests/fixtures/expected/json-oversized.out`](https://github.com/kjanat/envctl/blob/master/tests/fixtures/expected/json-oversized.out),
is a single 1 MiB line, so printing that diff stalled the job for good, past its
step limit and its cancel timeout. envctl now flushes each line instead of
calling `setvbuf` ([307da47](https://github.com/kjanat/envctl/commit/307da47)), and cuts printed diff lines at 200
characters ([974265c](https://github.com/kjanat/envctl/commit/974265c)), both in
[envctl#62](https://github.com/kjanat/envctl/pull/62).
