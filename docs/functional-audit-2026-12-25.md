# SystemChrono functional bug audit

2026-12-25 · [`main` at `67d2d25c6be8`](https://github.com/janhavelka/SystemChrono/commit/67d2d25c6be80228a6e1b6a2d760c477e16b863f)

**3 confirmed functional bugs.**

## Scope and evidence

Public API and implementation of clock accessors, elapsed helpers, stopwatch, elapsed timer arithmetic and time formatting. Reviewed example CLI call sites, platform contract and CI workflow.

Compiled the unchanged implementation on GCC 15.1.0 with controlled Arduino and ESP32 clock shims. Both builds passed assertions for the stopwatch start, stop, resume, reset, elapsed unit conversions, elapsed helper differences, ordinary timer arithmetic, formatting int64_t endpoints, invalid buffers and progression across the 32-bit microsecond wrap. The generic build changed the fake interrupt state from disabled to enabled. Both builds reproduced a lost subtraction at a fractional-unit boundary. The ESP32 shim additionally reproduced premature zero for negative timers. A separate strict ISO C++17 compile rejected addition and subtraction with int operands. The GNU C++11 compile accepted them with ambiguity warnings. These are host probes and source review. No hardware or SDK runtime validation was performed.

[`src/SystemChrono.cpp:23-127`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L23-L127) · [`src/SystemChrono.cpp:135-248`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L135-L248) · [`src/SystemChrono.cpp:254-459`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L254-L459) · [`include/SystemChrono/SystemChrono.h:29-114`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L29-L114) · [`include/SystemChrono/SystemChrono.h:139-419`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L139-L419) · [`examples/01_basic_bringup_cli/main.cpp:186-315`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/examples/01_basic_bringup_cli/main.cpp#L186-L315) · [`examples/01_basic_bringup_cli/main.cpp:373-399`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/examples/01_basic_bringup_cli/main.cpp#L373-L399) · [`README.md:145-151`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/README.md#L145-L151) · [`README.md:187-220`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/README.md#L187-L220) · [`.github/workflows/ci.yml:10-21`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/.github/workflows/ci.yml#L10-L21)

## 1. Generic timer reads enable previously disabled interrupts

[`src/SystemChrono.cpp:140-155`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L140-L155) · [`README.md:187-192`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/README.md#L187-L192)

**Reproduction** On a non-ESP32 Arduino core, invoke micros64() with interrupts already disabled, for example within an ISR or a caller-owned critical section.

**Observed behavior** The read always invokes interrupts() on exit. The fake-clock test confirmed that an initially disabled interrupt state becomes enabled. This can admit interrupts inside the caller's critical section or nested ISRs on platforms such as AVR, contradicting the documented ISR safety.

**Recommended fix** Use a platform-specific critical-section primitive that saves and restores the previous interrupt state. Define a supported fallback contract for cores without a suitable primitive.

**Regression test** Verify that calls with interrupts initially enabled and disabled preserve their respective states while returning correct time across a 32-bit wrap.

## 2. Signed millisecond and second timers reach zero before the requested interval

[`src/SystemChrono.cpp:366-375`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L366-L375) · [`src/SystemChrono.cpp:383-407`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L383-L407) · [`src/SystemChrono.cpp:418-427`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L418-L427) · [`src/SystemChrono.cpp:435-459`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L435-L459) · [`include/SystemChrono/SystemChrono.h:320-352`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L320-L352) · [`include/SystemChrono/SystemChrono.h:383-415`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L383-L415)

**Reproduction** Construct ElapsedMillis64(-1) or ElapsedSeconds64(-1) at a fixed clock, advance the clock by 1 microsecond and read the timer. Separately, read a zero-valued millisecond timer at age 500 microseconds and subtract 1.

**Observed behavior** Both negative timers report zero after 1 microsecond, respectively 999 and 999999 microseconds before their zero deadlines. Subtracting 1 from the zero-valued timer also reports zero immediately. The implementation uses signed truncation towards zero when converting an adjusted microsecond baseline to whole units. A caller comparing a signed timer against zero can act almost a full unit early, and the specified arithmetic on the reported value fails.

**Recommended fix** Convert signed microsecond differences to elapsed whole units with floor division, including negative values, so integer adjustments and threshold crossings preserve the declared timer unit.

**Regression test** Initialize negative one-unit timers and check the reported value stays negative through the last microsecond before each zero deadline, then becomes zero exactly at the deadline. Check addition and subtraction across zero at fractional-unit ages.

## 3. Ordinary integer addition and subtraction are ambiguous in standard C++

[`include/SystemChrono/SystemChrono.h:254-286`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L254-L286) · [`include/SystemChrono/SystemChrono.h:320-352`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L320-L352) · [`include/SystemChrono/SystemChrono.h:383-415`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/include/SystemChrono/SystemChrono.h#L383-L415) · [`README.md:145-151`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/README.md#L145-L151)

**Reproduction** Compile ElapsedMillis64 t(2), then ElapsedMillis64 next = t + 5 or auto previous = t - 3 with GCC using -std=c++17 -pedantic-errors.

**Observed behavior** Compilation fails because the implicit int64_t conversion allows built-in operators and the member operators accept int64_t, leaving neither candidate better on both operands. GCC's GNU C++11 mode accepts the expressions but warns about ISO C++ ambiguity. The advertised arithmetic is therefore unusable with ordinary integer literals on conforming strict compilers. All three timer types share the overload design.

**Recommended fix** Add unambiguous integral operand overloads for the adjusted-copy operators, preserving the implicit elapsed conversion and well-defined input conversion.

**Regression test** Compile all three types with ordinary int literals and int64_t operands under strict C++17 and verify the adjusted result preserves the timer type, baseline and expected reading.
