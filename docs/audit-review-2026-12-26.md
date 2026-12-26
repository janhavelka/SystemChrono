# SystemChrono audit review — 2026-12-26

**Only finding 3 demonstrates a defect on the ESP32-S2 and ESP32-S3 toolchains.**
Strict compilation rejects timer addition and subtraction with `int` literals.
Finding 1 concerns interrupt handling on some generic Arduino cores. Finding 2
warrants a documentation clarification. The [ESP-IDF readiness review](IDF_PORT_IMPLEMENTATION.md#audit-resolution)
accounts for the five earlier port findings.

The numbering follows the [original December 25 audit](https://github.com/janhavelka/SystemChrono/blob/6c88493b97fc8fe3ab14e3264ba9a09a03492b37/docs/functional-audit-2026-12-25.md),
including the item reclassified in the [December 26 follow-up](https://github.com/janhavelka/SystemChrono/blob/46eb73cf60ab524a5c5292fa7b33e071a14e9c8b/docs/functional-audit-2026-12-25.md).
The checks cover the audited code at `67d2d25` and the ESP-IDF port at
`c638de5`. Local source links refer to the port.

## 1. A clock read can re-enable interrupts

**Keep with narrower scope. Medium impact on affected cores.** The
[generic Arduino path](../src/SystemChrono.cpp#L133-L157) calls `noInterrupts()`,
reads `micros()` and then calls `interrupts()` without saving the entry state.
On a core where the last call always enables interrupts, a read inside a
caller-owned critical section can end the masking early. The
[README](../README.md#threading--timing-model) describes the pair under ISR
safety. Callers cannot infer that it preserves an existing mask.

The host stub modeled `interrupts()` as an unconditional enable. A call to
`micros64()` entered with interrupts disabled and returned with them enabled.
A second call entered and returned with interrupts enabled. The readings
correctly advanced from 4,294,967,295 to 4,294,967,296 µs across the wrap.
The test measured the interrupt flag only. It did not simulate nested ISRs.

The [audited source](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L135-L155)
selects the ESP clock with `ARDUINO_ARCH_ESP32`. The port uses `ESP_PLATFORM`.
Both local PlatformIO builds reference `esp_timer_get_time` in
`SystemChrono.cpp.o`. Neither uses the generic interrupt pair.

## 2. Signed rounding can hide a one-unit adjustment

**Reject the countdown claim. Keep a low-severity documentation issue.**
The [millisecond](../src/SystemChrono.cpp#L362-L408) and
[second](../src/SystemChrono.cpp#L414-L460) timers adjust a microsecond
baseline. A read divides the signed difference by the unit size, truncating
toward zero. One microsecond after initialization at −1, the differences
are −999 µs and −999,999 µs respectively. Both readings are zero. The API
specifies elapsed time and gives no guarantee that a negative reading stays
negative until a deadline.

The follow-up omits the separate subtraction case. Start two identical timers
at zero. Halfway through the first unit, subtract one unit from one timer.
Both `copy -= 1` and `original - int64_t{1}` produced the same results for
milliseconds and seconds.

| Time since start | Original | Adjusted |
| --- | ---: | ---: |
| Half a unit | 0 | 0 |
| One unit | 1 | 0 |
| Two units | 2 | 1 |

The adjustment persists. At 500 µs, for example, subtracting 1 ms moves the
difference from +500 to −500 µs. Both display as 0 ms. The comments for
[milliseconds](../include/SystemChrono/SystemChrono.h#L341-L359) and
[seconds](../include/SystemChrono/SystemChrono.h#L404-L422) promise a change
to the *reported* value. Clarify that the adjustment precedes conversion to
whole units. The evidence alone does not justify switching to floor division.

## 3. Integer literals can make timer addition and subtraction ambiguous

**Keep. Medium impact for callers compiling these expressions strictly.**
For [microseconds](../include/SystemChrono/SystemChrono.h#L261-L293),
[milliseconds](../include/SystemChrono/SystemChrono.h#L327-L359) and
[seconds](../include/SystemChrono/SystemChrono.h#L390-L422), the member
operator matches the timer exactly and converts the `int` to `int64_t`.
Built-in arithmetic converts the timer to `int64_t` and matches the `int`
exactly. Neither candidate wins on both operands.

| Expression for timer `t` | `-std=c++17 -pedantic-errors` | `-std=gnu++11` |
| --- | --- | --- |
| `t + 1`, `t - 1` | All six rejected as ambiguous | All six accepted with warnings |
| `t + int64_t{1}`, `t - int64_t{1}` | All six retain the timer type | All six retain the timer type |
| `t = 0`, `t += 1`, `t -= 1`, `t >= 3` | Accepted | Accepted |

Use an explicit `int64_t` operand to obtain an adjusted copy portably.
The [Arduino](../examples/01_basic_bringup_cli/main.cpp#L378-L380) and
[ESP-IDF](../examples/espidf_basic/main/main.cpp#L279-L280) heartbeats use
comparison and reset, so their successful builds do not exercise the ambiguity.

## Evidence and limits

- Host GCC 15.2.0 compiled the unchanged sources with controlled clock and
  interrupt stubs for generic Arduino and ESP32 Arduino on both revisions,
  plus pure ESP-IDF on the port. The ESP32 Arduino probes defined both ESP
  macros. The pure ESP-IDF probe used only `ESP_PLATFORM`.
- Both Xtensa GCC 8.4.0 toolchains reproduced the table in separate syntax
  checks against the port's public header. The host also verified that
  adjusted copies advanced with the clock and left the source unchanged.
- Both Arduino CLI builds passed with `.\scripts\pio.cmd run -e cli_esp32s3 -e cli_esp32s2`.
  No device or ISR execution was tested.
