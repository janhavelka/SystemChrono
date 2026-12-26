# SystemChrono

[![CI](https://github.com/janhavelka/SystemChrono/actions/workflows/ci.yml/badge.svg)](https://github.com/janhavelka/SystemChrono/actions/workflows/ci.yml)

SystemChrono provides a 64-bit monotonic clock, elapsed timers, a stopwatch
and time formatting for Arduino and ESP-IDF. Use it to measure intervals
since boot. It needs no initialization, background task or periodic update
on ESP32.

The latest published release is **v1.2.0**. Native ESP-IDF support and the
timer fixes in [Unreleased](CHANGELOG.md) require a checkout containing those
changes. The version string stays at the last release until the next release.

## Quickstart

Include `SystemChrono/SystemChrono.h` and compile `src/SystemChrono.cpp` once.
PlatformIO uses `library.json` to locate the source and headers.
For native ESP-IDF, follow the [component guide](docs/IDF_PORT.md).

Call this function from your application loop. The timer advances whenever
the platform clock advances.

```cpp
#include "SystemChrono/SystemChrono.h"

bool heartbeatDue() {
  static SystemChrono::ElapsedMillis64 heartbeat;
  if (heartbeat < 1000) {
    return false;
  }
  heartbeat = 0;
  return true;
}
```

Resetting to zero starts the next interval at the time of the check. To keep
the original schedule, use `heartbeat -= 1000` instead. Each successful call
then accounts for one interval, including when the loop runs late.

## Examples and builds

Run these commands from the repository root. CI uses PlatformIO Core 6.1.19
with `espressif32@7.0.1` for Arduino and ESP-IDF v6.0.1 for the native example.

| Board | PlatformIO environment | IDF target |
| --- | --- | --- |
| ESP32-S3-DevKitC-1 | `cli_esp32s3` | `esp32s3` |
| ESP32-S2-Saola-1 | `cli_esp32s2` | `esp32s2` |

### Arduino

On Windows use the repository wrapper for the VS Code-managed PlatformIO
installation. Build both boards, then optionally upload and monitor the S3.

```powershell
.\scripts\pio.cmd run -e cli_esp32s3 -e cli_esp32s2
.\scripts\pio.cmd run -e cli_esp32s3 -t upload
.\scripts\pio.cmd device monitor -e cli_esp32s3
```

On other systems use `pio` in place of `.\scripts\pio.cmd`. Substitute
`cli_esp32s2` for the S2. Both environments build
`examples/01_basic_bringup_cli` with a 115200 baud monitor. The S3 build
defines `BOARD_HAS_PSRAM`. Check your module's flash and PSRAM configuration
before uploading.

### Native ESP-IDF

With ESP-IDF activated, build the S3 example or substitute `esp32s2`.

```sh
idf.py -C examples/espidf_basic set-target esp32s3 build
```

Both CLIs print a heartbeat every five seconds and accept the same 16
commands. Send `help` for the list. Use `stamp` followed by `since` to
measure an interval or `start`, `stop`, `resume`, `elapsed` and `reset` to
exercise the stopwatch.

Arduino uses `Serial` and `delayMicroseconds(50)` for the `measure` command.
Native IDF uses standard input and output, FreeRTOS scheduling and
`esp_rom_delay_us(50)`. Console formatting and build metadata can differ.

## API reference

All names below are in the `SystemChrono` namespace. Time values are signed
`int64_t`. Use timestamps from the same clock, boot and unit.

| Unit | Time since boot | Time since a saved reading | Elapsed timer |
| --- | --- | --- | --- |
| Microseconds | `micros64()` | `microsSince(startUs)` | `ElapsedMicros64` |
| Milliseconds | `millis64()` | `millisSince(startMs)` | `ElapsedMillis64` |
| Seconds | `seconds64()` | `secondsSince(startS)` | `ElapsedSeconds64` |

The `*Since()` helpers subtract timestamps in the specified unit. For example,
`millisSince()` counts millisecond boundaries. Use `microsSince()` to retain
the fraction before converting the interval to whole milliseconds.

### Elapsed timer classes

A default timer starts at zero. Reading it implicitly converts it to
`int64_t`. Assign a number to set the elapsed value. Copying a timer preserves
its microsecond baseline. The lowercase aliases `elapsedMicros64`,
`elapsedMillis64` and `elapsedSeconds64` remain available.

```cpp
#include "SystemChrono/SystemChrono.h"

SystemChrono::ElapsedMillis64 timer(2);
auto ahead = timer + 1;   // A running copy one millisecond ahead
auto behind = timer - 1;  // A running copy one millisecond behind
```

Use `+=` and `-=` to adjust the original timer. The copy operators accept
integer literals, `int32_t`, `uint32_t` and `int64_t` offsets. Forwarding is
limited to integer types whose entire range fits in `int64_t`. The original
signed members remain addressable as `&T::operator+` and `&T::operator-`.

Timer arithmetic saturates at the signed 64-bit limits. Adjustments shift
the microsecond baseline before conversion. Milliseconds and seconds truncate
toward zero. For example, at age 500 µs a millisecond timer reads 0.
Subtracting 1 ms moves the difference to −500 µs, which also reads 0.
At age 1,000 µs the original reads 1 and the adjusted copy reads 0.
A timer set to −1 ms reads 0 after just 1 µs. For a deadline, compare
elapsed time from zero with a positive interval.

### Stopwatch

A new `Stopwatch` is stopped with zero accumulated time.

| Method | Effect |
| --- | --- |
| `start()` | Clear the total and start timing |
| `stop()` | Accumulate the current interval and pause |
| `resume()` | Continue from the accumulated total |
| `reset()` | Clear the total and keep the current running or stopped state |
| `elapsedMicros()`, `elapsedMillis()`, `elapsedSeconds()` | Read the total, including the current interval if running |
| `isRunning()` | Check whether the stopwatch is running |

### Formatting and error handling

`formatTimeTo(us, out, outLen)` formats a timestamp or duration.
`formatNowTo(out, outLen)` samples the clock first. Both require at least
`TIME_FORMAT_BUFFER_SIZE` bytes (32), including space for the terminating
null byte. Hours are unpadded and can exceed 23. Sub-millisecond digits are
discarded and negative inputs retain their sign.

```cpp
#include <stdio.h>
#include "SystemChrono/SystemChrono.h"

void printDuration() {
  char text[SystemChrono::TIME_FORMAT_BUFFER_SIZE];
  const auto status = SystemChrono::formatTimeTo(-3723456789LL, text, sizeof(text));
  puts(status.ok() ? text : status.msg);  // Prints -1:02:03.456 on success
}
```

Check `status.ok()` before using the buffer. A null or undersized buffer
returns `Err::INVALID_CONFIG`. A platform formatting failure returns
`Err::INTERNAL_ERROR`. Inspect `status.detail` and the static `status.msg`
for diagnostics. Arduino-only `formatTime(us)` and `formatNow()` return a
`String` and use an empty string on failure.

## Threading and timing

Clock reads are bounded and non-blocking. ESP32 Arduino and native ESP-IDF
call `esp_timer_get_time()` directly. Its clock read is thread-safe and
ISR-safe. This does not guarantee that formatting or shared timer mutations
are safe in an ISR. Serialize access to any timer or stopwatch that another
caller modifies.

### Other Arduino platforms

SystemChrono counts observed wraps of the low 32 bits of `micros()`. Take
the first sample before the first wrap and keep successive samples strictly
less than 2^32 µs (about 71.6 minutes) apart. A complete unobserved wrap
cannot be recovered.

- **Arduino AVR** protects the sample and wrap update with avr-libc's
  `ATOMIC_BLOCK(ATOMIC_RESTORESTATE)`, restoring the incoming interrupt state.
- **Other generic Arduino cores** leave the interrupt mask untouched. Use
  one execution context or serialize **all** clock readers together,
  including separate timers, stopwatches, elapsed helpers and `formatNowTo()`.
  The core's own `micros()` must preserve the caller's mask. Check the core's
  ISR restrictions before reading from an interrupt.

## Resource ownership and memory

Applications own scheduling, console output and hardware. The library owns
no pins, buses, tasks or storage and performs no NVS operations. Clock reads,
elapsed timers, the stopwatch and caller-buffer formatters allocate no heap
memory. Arduino `String` wrappers may allocate.

## Verification and versioning

Run `python scripts/run_host_tests.py` with Python 3 and `g++` on your path.
The suite uses controlled clocks for generic Arduino, AVR, ESP32 Arduino
and native IDF under GNU C++11 and strict C++17. See
[Contributing](CONTRIBUTING.md) for the other CI checks.

`library.json` supplies the semantic version. After an intentional version
change, run `python scripts/generate_version.py sync` to update
`include/SystemChrono/Version.h`, `idf_component.yml` and the Doxygen project
number. The `check` command reports drift without writing files.

Include `SystemChrono/Version.h` for `VERSION`, `VERSION_FULL` and build
metadata. PlatformIO syncs stale version files before building and injects
the build timestamp, Git commit and tracked-file status into project sources.
Without those definitions, the compiler supplies the date and time and Git
fields default to `"unknown"`.

Generate the API reference with `doxygen Doxyfile`. Open
`docs/doxygen/html/index.html`.

[Changelog](CHANGELOG.md) · [Security policy](SECURITY.md) · [MIT license](https://github.com/janhavelka/SystemChrono/blob/main/LICENSE)
