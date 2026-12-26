# SystemChrono functional review

2026-12-25 · [`main` at `67d2d25c6be8`](https://github.com/janhavelka/SystemChrono/commit/67d2d25c6be80228a6e1b6a2d760c477e16b863f)

**Two defects and a signed rounding case.** Rechecked on December 26 with a host clock and strict C++17 compilation. The microsecond interrupt finding applies only to the generic Arduino branch.

## Original scope and evidence

Public API and implementation of clock accessors, elapsed helpers, stopwatch, elapsed timer arithmetic and time formatting. Reviewed example CLI call sites, platform contract and CI workflow.

Compiled the unchanged implementation on GCC 15.1.0 with controlled Arduino and ESP32 clock shims. Both builds passed assertions for the stopwatch start, stop, resume, reset, elapsed unit conversions, elapsed helper differences, ordinary timer arithmetic, formatting int64_t endpoints, invalid buffers and progression across the 32-bit microsecond wrap. The generic build changed the fake interrupt state from disabled to enabled. The tests also observed truncation of negative fractional units, discussed below. A separate strict ISO C++17 compile rejected addition and subtraction with int operands. The GNU C++11 compile accepted them with ambiguity warnings. These are host probes and source review. No hardware or SDK runtime validation was performed.

[`src/SystemChrono.cpp:23-127`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L23-L127) · [`src/SystemChrono.cpp:135-248`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L135-L248) · [`src/SystemChrono.cpp:254-459`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L254-L459) · [`include/SystemChrono/SystemChrono.h:29-114`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L29-L114) · [`include/SystemChrono/SystemChrono.h:139-419`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L139-L419) · [`examples/01_basic_bringup_cli/main.cpp:186-315`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/examples/01_basic_bringup_cli/main.cpp#L186-L315) · [`examples/01_basic_bringup_cli/main.cpp:373-399`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/examples/01_basic_bringup_cli/main.cpp#L373-L399) · [`README.md:145-151`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/README.md#L145-L151) · [`README.md:187-220`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/README.md#L187-L220) · [`.github/workflows/ci.yml:10-21`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/.github/workflows/ci.yml#L10-L21)

## 1. Generic timer reads can re-enable interrupts on exit

**Medium severity.** The generic wrapper calls `interrupts()` without preserving the prior state. The host shim entered with interrupts disabled and left enabled. The ESP32 timer path bypasses this code.

[`src/SystemChrono.cpp:140-155`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L140-L155) · [`README.md:187-192`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/README.md#L187-L192)

**Reproduction** On a non-ESP32 Arduino core, invoke micros64() with interrupts already disabled, for example within an ISR or a caller-owned critical section.

**Observed behavior** The read always invokes interrupts() on exit. The fake-clock test confirmed that an initially disabled interrupt state becomes enabled. This can admit interrupts inside the caller's critical section or nested ISRs on platforms such as AVR, contradicting the documented ISR safety.

**Recommended fix** Use a platform-specific critical-section primitive that saves and restores the previous interrupt state. Define a supported fallback contract for cores without a suitable primitive.

**Regression test** Verify that calls with interrupts initially enabled and disabled preserve their respective states while returning correct time across a 32-bit wrap.

## 3. Strict C++ rejects some arithmetic with ordinary integer literals

**Medium severity.** Strict C++17 rejected `timer + 1` because both the conversion to `int64_t` and the member overload participate. Explicit `int64_t` operands avoid that ambiguity. The result depends on compiler mode.

[`include/SystemChrono/SystemChrono.h:254-286`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L254-L286) · [`include/SystemChrono/SystemChrono.h:320-352`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L320-L352) · [`include/SystemChrono/SystemChrono.h:383-415`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L383-L415) · [`README.md:145-151`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/README.md#L145-L151)

**Reproduction** Compile ElapsedMillis64 t(2), then ElapsedMillis64 next = t + 5 or auto previous = t - 3 with GCC using -std=c++17 -pedantic-errors.

**Observed behavior** In strict C++17, ordinary `int` operands make the member and built-in candidates ambiguous. GNU mode can accept the same source with warnings. Assignment and compound operators have separate resolution rules.

**Recommended fix** Add unambiguous integral operand overloads for the adjusted-copy operators, preserving the implicit elapsed conversion and well-defined input conversion.

**Regression test** Compile all three types with ordinary int literals and int64_t operands under strict C++17 and verify the adjusted result preserves the timer type, baseline and expected reading.

## Signed rounding behavior (former item 2)

The host check returned zero one microsecond after initialization at minus one millisecond or second. Signed integer division truncates the negative fraction toward zero. The public elapsed-time contract does not promise a countdown rounding rule. This is a limitation of comparing the whole-unit reading with zero. No change of rounding policy follows from the test.

[`src/SystemChrono.cpp:366-375`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L366-L375) · [`src/SystemChrono.cpp:383-407`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L383-L407) · [`src/SystemChrono.cpp:418-427`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L418-L427) · [`src/SystemChrono.cpp:435-459`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L435-L459) · [`include/SystemChrono/SystemChrono.h:320-352`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L320-L352) · [`include/SystemChrono/SystemChrono.h:383-415`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L383-L415)
