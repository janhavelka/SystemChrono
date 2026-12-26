# Fix and verify the SystemChrono timer audit findings

Act as the lead embedded engineer in this checkout. Complete the three
[reviewed findings](../audit-review-2026-12-26.md) in one assignment, from
reproduction through implementation, independent review, push and CI. Preserve
the finding numbers in your report. The five [ESP-IDF readiness findings](../IDF_PORT_IMPLEMENTATION.md#audit-resolution)
are closed on this branch. Use them as regression checks.

## 1. Establish the baseline

1. Read [AGENTS.md](../../AGENTS.md) and any applicable nested instructions.
   Fetch, inspect the current branch, upstream, divergence and working tree.
   Fast-forward only when safe. Record the starting SHA and unrelated edits.
   Stay on the existing branch. Never stash, discard, stage or commit someone
   else's work. Do not create branches or worktrees.
2. Read [CI](../../.github/workflows/ci.yml), [platformio.ini](../../platformio.ini),
   [README.md](../../README.md), the public [header](../../include/SystemChrono/SystemChrono.h),
   [implementation](../../src/SystemChrono.cpp) and the
   [Arduino](../../examples/01_basic_bringup_cli/main.cpp) and
   [IDF](../../examples/espidf_basic/main/main.cpp) CLI call sites.
   Check for existing tests and reuse them. Reconcile any changes since the
   review with the code actually checked out. Avoid duplicating a fix.
3. Before editing, summarize the intended file changes, ownership and tests.
   Keep the library bounded, allocation-free in the affected paths and free
   of new runtime dependencies, logging, tasks, delays and storage. Preserve
   public signatures, implicit conversions, object layout and legacy aliases.
   No version bump, generated-file edits, release or tag.

## 2. Spawn subagents and coordinate their work

Spawn three subagents with the following assignments. Give each the repository
instructions, audit, starting SHA and acceptance criteria below. Use the same
checkout. Only the lead may mutate Git, run shared firmware builds or manage CI.

| Owner | Files and responsibility |
| --- | --- |
| Arithmetic agent | Own `include/SystemChrono/SystemChrono.h` for findings 2 and 3. Check overload resolution, baseline semantics and Doxygen. |
| Clock agent | Own `src/SystemChrono.cpp` for finding 1. Verify actual core primitives and return the exact support and serialization contract to the lead. |
| Test agent | Own host tests, private stubs and their runner. Reproduce the original failures independently. Return commands, diagnostics and the test matrix. |
| Lead | Own README, changelog, CI registration and integration. Update clock Doxygen after the arithmetic agent hands back the header. Check every diff and rerun tests personally. |

Have the test agent capture the baseline before production edits or use the
starting sources from `git show` in a temporary directory. Preserve any
relevant local differences. Isolate temporary outputs per agent. Require each
agent to report changed files, evidence, assumptions and unresolved risks.
If capacity is limited, schedule assignments in sequence. If delegation is
unavailable, perform and disclose the separate passes yourself.

## 3. Implement and prove each correction

### Finding 1 — Preserve the caller's interrupt state

- In `micros64Impl()`, keep `ESP_PLATFORM` first. Both ESP32 Arduino and
  pure IDF must continue calling `esp_timer_get_time()` directly. Keep generic
  Arduino headers and critical-section code out of the IDF path.
- Reproduce the defect with a generic Arduino stub where `interrupts()`
  unconditionally enables interrupts. A call entered with interrupts disabled
  currently returns with them enabled.
- Where a core provides a verified save/disable/restore primitive, preserve
  the exact incoming mask around the clock sample and the complete shared
  `last`/`high` update. Restore it on every exit. Keep platform details private
  and narrowly guarded. Cite the core API or inspected header for each guard.
  Avoid guessing support from a CPU family alone.
- For a core without a verified primitive, use an explicit single-context
  fallback that leaves the caller's mask untouched. Require caller serialization
  across **all** readers of that shared clock, including timer and stopwatch
  calls. Document any loss of implicit protection and the requirement that
  the core's own `micros()` preserve the mask. Never leave an unconditional
  enable, silently remove protection across all cores, or promise universal
  ISR or multicore safety.
- Test enabled and disabled entry, an already-masked caller, equal samples,
  and a derived accessor. Instrument each new guarded path and the portable
  fallback. Verify no transient enable while masked and exactly one rollover.
  Feed all five samples below in order in one fresh process. Keep fake time
  monotonic across tests or start a new process to reset the wrap tracker.

| Raw `micros()` | Expected `micros64()` in a fresh process |
| --- | ---: |
| `0xfffffffe` | 4294967294 |
| `0xffffffff` | 4294967295 |
| `0x00000000` | 4294967296 |
| `0x00000000` | 4294967296 |
| `0x00000001` | 4294967297 |

### Finding 2 — Clarify signed rounding without changing it

Keep the microsecond baseline, saturating arithmetic and signed division
toward zero. Do not introduce floor division, clamp negative readings or
turn elapsed timers into countdown timers. Correct the read and arithmetic
comments for `ElapsedMillis64` and `ElapsedSeconds64`. Explain that an adjustment
changes the baseline before conversion, so the displayed integer can stay
unchanged when crossing zero.

Use a controlled clock for both classes. Let `U` be 1,000 or 1,000,000 µs.
Construction and assignment to −1 must read −1 immediately and 0 at ages
1 µs, `U - 1` µs and `U` µs. Separately start at zero. At age `U / 2` make
one adjusted copy with `t - 1` and another with `copy -= 1`. Observe the same
objects at all three times. Use `int64_t{1}` to isolate rounding on the
pre-fix build. Check the inverse addition as well.

| Age | Original | Each adjusted copy |
| --- | ---: | ---: |
| `U / 2` | 0 | 0 |
| `U` | 1 | 0 |
| `2 * U` | 2 | 1 |

### Finding 3 — Resolve adjusted-copy arithmetic for integer operands

- Reproduce all six ambiguous expressions under strict C++17 using `t + 1`
  and `t - 1` on `ElapsedMicros64`, `ElapsedMillis64` and `ElapsedSeconds64`.
  Record the GNU C++11 diagnostics too. Keep those literal expressions in
  the passing tests. Casting every call site would hide the defect.
- Preserve the existing `int64_t` operators and implicit elapsed read. Prefer
  C++11-compatible, narrowly constrained integral overloads that forward
  exactly once to the existing signed operators. Limit new forwarding to
  integral types whose entire range fits in `int64_t`. Cover ordinary `int`,
  `int32_t` and `uint32_t`, including `UINT32_MAX` held in a typed variable.
  Guard against duplicate typedef overloads, recursion and silent narrowing.
  Avoid unconstrained templates, new floating-point semantics and negating
  `INT64_MIN`. Preserve the source baseline and sub-unit precision.
- For each timer type `T`, check const and mutable operands. Use
  `std::is_same<decltype(t + 1), T>::value` and the subtraction equivalent
  in compile-time assertions. Repeat with named integer variables and
  `int64_t{1}`. With a frozen clock and `T t(2)`, verify readings 3 and 1
  while `t` stays 2. Advance one unit and expect 4, 2 and 3 respectively.
- Check negative offsets, `INT64_MIN` and `INT64_MAX` against the existing
  saturating operations on independent copies. Verify `t = 0`, `t += 1`,
  `t -= 1`, `t >= 3`, copy assignment and the lowercase aliases still work.

## 4. Make the evidence reproducible

Add a small permanent host suite, for example under `test/host/` with
`scripts/run_host_tests.py`. Use the real header and compile
`src/SystemChrono.cpp` as a separate translation unit. Keep fake headers on
test-only include paths. Use deterministic inputs, temporary build directories
and a nonzero exit on any compile or runtime failure. No sleeps, hardware,
new package dependencies or production test switches.

Run each configuration with `-std=c++17 -pedantic-errors` and `-std=gnu++11`,
both with `-Wall -Wextra -Werror`. Keep assertions active. Test each additional
platform guard you introduce.

| Build | Defines | Required evidence |
| --- | --- | --- |
| Generic Arduino | `ARDUINO` | Exercise wrap tracking and mask behavior with controlled `micros()`. |
| ESP32 Arduino | `ARDUINO`, `ARDUINO_ARCH_ESP32`, `ESP_PLATFORM` | Use the ESP timer, zero generic clock or mask calls, Arduino wrappers available. |
| Native IDF | `ESP_PLATFORM` only | No Arduino headers on the include path. Exercise `formatTimeTo()` and `formatNowTo()` with fixed buffers. |

Register the host runner in the existing Ubuntu `validate-library` job if no
equivalent check exists. Preserve triggers, matrices, generated checks and
dependency pins (currently PlatformIO 6.1.19, `espressif32@7.0.1` and
ESP-IDF v6.0.1). Keep test sources out of firmware builds.
Preserve CLI parity. If an IDF example change proves necessary, follow
AGENTS.md for the checker and both sets of documentation.

Update README sections on elapsed timers, threading, timing and other
Arduino platforms. State that successive wrap samples must be less than
`2^32` µs apart. Document the fallback contract, signed rounding example,
ordinary arithmetic and host command. Update public Doxygen and
`CHANGELOG.md` under `[Unreleased]`. Preserve the historical audit evidence.

## 5. Verify, audit your own work and deliver

Run these checks from the repository root on Windows. Substitute the host
runner's actual name if reusing an existing equivalent.

```powershell
python -c "import json; json.load(open('library.json'))"
python scripts/generate_version.py check
python scripts/check_idf_example_contract.py
python scripts/run_host_tests.py
.\scripts\pio.cmd run -e cli_esp32s3 -e cli_esp32s2
git diff --check
```

Check each exit code. On Windows use the repository wrapper exclusively.
If it cannot find the managed Core, stop and report it as AGENTS.md requires.
On other hosts use the matching CI commands. If ESP-IDF v6.0.1 is available
locally, build the native example for each target in isolated build output.
Otherwise verify both native builds in CI and state the local limitation.

Neither CLI exercises the six ambiguous expressions. Also compile a small
public-header probe containing the finding 3 type assertions with each
available `xtensa-esp32s2-elf-g++` and `xtensa-esp32s3-elf-g++`. Use
`-Iinclude -DESP_PLATFORM -fsyntax-only` and both sets of host dialect and
warning flags above. Record compiler versions and any unavailable checks.

1. **Self-audit before committing.** Read the complete diff against the
   starting state, including new files. Trace each requirement to code and
   a test. Check for mask leaks, races, extra clock reads, lost fractions,
   overload regressions, overflow, test-only code in production and stale
   documentation. Confirm the pre-fix failures came from the intended causes.
2. **Get an independent review.** Spawn a read-only reviewer or reassign
   agents to cross-review work they did not author. Request file and line
   evidence, a failing case and severity for each concern. Validate each
   concern yourself. Fix confirmed issues and repeat affected checks and
   review until the acceptance criteria hold.
3. **Deliver through Git.** Stage only owned hunks, inspect the staged diff
   and run `git diff --cached --check`. Commit and push verified meaningful
   chunks per AGENTS.md. Confirm upstream synchronization. Never force-push,
   bypass hooks or weaken checks.
4. **Verify the final SHA.** Treat this as a major API and CI change. Match
   `git rev-parse HEAD` to the GitHub Actions run's `headSha`. Use
   `gh run list --commit <sha> --json databaseId,headSha,status,conclusion,url`
   and `gh run watch <run-id> --exit-status`
   or equivalent. Reuse the push run, dispatch only if needed. Verify host
   tests, validation and all four firmware builds. Diagnose failures, fix
   their cause, push and verify the new SHA. Report blocked checks honestly.
5. **Report in at most ten bullets.** Give each finding's disposition,
   changed files, before/after evidence, review outcomes, remaining platform
   limits, local and CI results, commit SHA, run link and synchronization
   status. Distinguish host simulation, target compilation and device tests.
