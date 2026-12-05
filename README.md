# SystemChrono

64-bit monotonic time helpers for Arduino and ESP-IDF, using
`esp_timer_get_time()` on ESP32/IDF and rollover-tracked `micros()` on generic
Arduino platforms.

[![CI](https://github.com/janhavelka/SystemChrono/actions/workflows/ci.yml/badge.svg)](https://github.com/janhavelka/SystemChrono/actions/workflows/ci.yml)

## Features

- **64-bit time accessors:** `micros64()`, `millis64()`, `seconds64()` - no 70-minute rollover
- **Elapsed helpers:** `microsSince()`, `millisSince()`, `secondsSince()` for interval checks
- **Elapsed timer classes:** `ElapsedMicros64`, `ElapsedMillis64`, `ElapsedSeconds64` for non-blocking intervals
- **Stopwatch:** Start/stop/resume/reset with microsecond precision
- **Human-readable formatting:** allocation-free `formatTimeTo()` / `formatNowTo()` plus Arduino-only `String` wrappers
- **ESP32/ESP-IDF optimized:** Uses `esp_timer_get_time()` for true 64-bit monotonic time
- **Arduino compatible:** Falls back to wrap-tracked `micros()` on non-ESP32 Arduino platforms

## Quickstart

```bash
# Clone
git clone https://github.com/janhavelka/SystemChrono.git
cd SystemChrono

# Build for ESP32-S3
pio run -e cli_esp32s3

# Upload and monitor
pio run -e cli_esp32s3 -t upload && pio device monitor -e cli_esp32s3
```

## Supported Targets

| Board                 | Environment           | Notes        |
| --------------------- | --------------------- | ------------ |
| ESP32-S3-DevKitC-1    | `cli_esp32s3`         | PSRAM enabled |
| ESP32-S2-Saola-1      | `cli_esp32s2`         | USB CDC      |

## Usage

### Basic Time Accessors

```cpp
#include "SystemChrono/SystemChrono.h"

using namespace SystemChrono;

void loop() {
  // 64-bit timestamps - no 70-minute rollover
  int64_t us = micros64();
  int64_t ms = millis64();
  int64_t s = seconds64();
  
  Serial.printf("micros=%lld millis=%lld seconds=%lld\n",
                (long long)us, (long long)ms, (long long)s);
}
```

### Elapsed Timer Classes

```cpp
#include "SystemChrono/SystemChrono.h"

using namespace SystemChrono;

ElapsedMillis64 heartbeat;

void loop() {
  // Non-blocking 1-second interval
  if (heartbeat >= 1000) {
    heartbeat = 0;  // Reset timer
    Serial.println("Tick!");
  }
}
```

### Stopwatch

```cpp
#include "SystemChrono/SystemChrono.h"

using namespace SystemChrono;

Stopwatch sw;

void measureSomething() {
  sw.start();
  
  // ... do work ...
  
  sw.stop();
  Serial.printf("Elapsed: %lld ms\n", (long long)sw.elapsedMillis());
}
```

### Human-Readable Formatting

```cpp
#include "SystemChrono/SystemChrono.h"

using namespace SystemChrono;

void printUptime() {
  char timeBuf[TIME_FORMAT_BUFFER_SIZE];

  // Deterministic, allocation-free formatting (recommended in production)
  if (formatNowTo(timeBuf, sizeof(timeBuf)).ok()) {
    Serial.println(timeBuf);
  }

  // Arduino-only String wrappers remain available for convenience
  Serial.println(formatNow());
}
```

## API Reference

### Free Functions

| Function                          | Description                                    |
| --------------------------------- | ---------------------------------------------- |
| `int64_t micros64()`              | Monotonic microseconds since boot              |
| `int64_t millis64()`              | Monotonic milliseconds since boot              |
| `int64_t seconds64()`             | Monotonic seconds since boot                   |
| `int64_t microsSince(int64_t)`    | Elapsed microseconds since timestamp           |
| `int64_t millisSince(int64_t)`    | Elapsed milliseconds since timestamp           |
| `int64_t secondsSince(int64_t)`   | Elapsed seconds since timestamp                |
| `Status formatTimeTo(int64_t, char*, size_t)` | Allocation-free format into caller buffer |
| `Status formatNowTo(char*, size_t)` | Allocation-free format into caller buffer    |
| `String formatTime(int64_t)`      | Arduino-only wrapper returning `HH:MM:SS.mmm`  |
| `String formatNow()`              | Arduino-only wrapper returning current time    |

### Stopwatch Class

| Method                    | Description                                |
| ------------------------- | ------------------------------------------ |
| `void start()`            | Reset and start                            |
| `void stop()`             | Stop and accumulate elapsed time           |
| `void resume()`           | Resume without clearing accumulated time   |
| `void reset()`            | Clear accumulated time                     |
| `int64_t elapsedMicros()` | Get accumulated microseconds               |
| `int64_t elapsedMillis()` | Get accumulated milliseconds               |
| `int64_t elapsedSeconds()`| Get accumulated seconds                    |
| `bool isRunning()`        | Check if currently running                 |

### Elapsed Timer Classes

All three classes (`ElapsedMicros64`, `ElapsedMillis64`, `ElapsedSeconds64`) support:

- Implicit conversion to `int64_t` (returns elapsed time)
- Assignment `= 0` to reset
- Arithmetic operators `+=`, `-=`, `+`, `-`

## Versioning

The library version is defined in [library.json](library.json). `include/SystemChrono/Version.h`, `idf_component.yml` and the `Doxyfile` `PROJECT_NUMBER` are generated from it:

```bash
python scripts/generate_version.py sync    # rewrite generated files after a version change
python scripts/generate_version.py check   # read-only; exits 1 if anything is out of date
```

`Version.h` is tracked and deterministic (no timestamp, no Git data), so builds do not modify the working tree and ESP-IDF consumers get a valid header. PlatformIO builds run the same script as `pre:` and `post:` extra scripts: the `pre:` run syncs only when files differ, and the `post:` run injects build date, time, Git commit and dirty state as compile definitions (`SYSTEMCHRONO_BUILD_DATE`, `SYSTEMCHRONO_BUILD_TIME`, `SYSTEMCHRONO_BUILD_TIMESTAMP`, `SYSTEMCHRONO_GIT_COMMIT`, `SYSTEMCHRONO_GIT_STATUS`) into project sources only, so repeat builds reuse the compiled framework. Without them (for example in ESP-IDF) the build constants use `__DATE__`/`__TIME__` and `"unknown"`. CI runs `check`.

```cpp
#include "SystemChrono/Version.h"

Serial.println(SystemChrono::VERSION);           // "1.2.0"
Serial.println(SystemChrono::VERSION_FULL);      // "1.2.0 (a1b2c3d, 2026-02-10 15:30:00, clean)" in PlatformIO builds
Serial.println(SystemChrono::BUILD_TIMESTAMP);   // "2026-02-10 15:30:00"
Serial.println(SystemChrono::GIT_COMMIT);        // "a1b2c3d"
```

## Examples

| Example                  | Description                                      |
| ------------------------ | ------------------------------------------------ |
| `01_basic_bringup_cli`   | Interactive CLI demonstrating all features       |

Useful CLI diagnostics: `help`, `version`, `info`, `status`, and `config`.
`config` reports the static formatting buffer size and selected time source.

### Building Examples

```bash
# CLI example (S3)
pio run -e cli_esp32s3 -t upload
pio device monitor -e cli_esp32s3

# CLI example (S2)
pio run -e cli_esp32s2 -t upload
pio device monitor -e cli_esp32s2

# Native ESP-IDF CLI, from examples/espidf_basic when idf.py is available
idf.py set-target esp32s3
idf.py build
```

The ESP-IDF example uses `app_main`, FreeRTOS, POSIX stdin, `esp_rom_delay_us`,
and fixed C buffers directly. It intentionally does not use Arduino
compatibility facades. Its command set mirrors the Arduino CLI commands listed
by `help`.

## Threading & Timing Model

- **Single-threaded:** All functions safe to call from main loop
- **Non-blocking:** No delays or waits
- **ISR safety (ESP32/ESP-IDF):** `micros64()` uses `esp_timer_get_time()` which is ISR-safe
- **ISR safety (generic Arduino):** Uses `noInterrupts()`/`interrupts()` briefly for wrap tracking

## Resource Ownership

- No pins, buses, tasks, or peripherals are owned by this library
- Time source is platform-provided (`esp_timer_get_time()` or Arduino `micros()`)
- No hidden storage or NVS side effects

## Memory

- No heap allocations in `micros64()`, elapsed helpers, `Stopwatch`, or elapsed timer classes
- `formatTimeTo()` and `formatNowTo()` are allocation-free
- `formatTime()` and `formatNow()` are Arduino-only `String` wrappers and may allocate heap memory

## Error Handling

- Allocation-free formatting APIs return `Status` and never fail silently
- Invalid formatting buffer configuration returns `Err::INVALID_CONFIG`
- Use `status.ok()` for success; `Status::Ok()` / `Status::Error(...)` and free
  `Ok()` / `Error(...)` helpers are available
- `status.inProgress()` is reserved for transient `RESOURCE_BUSY` statuses

## Platform Notes

### ESP32 / ESP-IDF
Uses `esp_timer_get_time()` for true 64-bit monotonic microseconds since boot.
Pure ESP-IDF callers use `formatTimeTo()` and `formatNowTo()` with
caller-provided buffers; Arduino `String` helpers are not part of the IDF API.

### Other Arduino Platforms
Extends 32-bit `micros()` to 64-bit via wrap tracking. Requires periodic calls (at least once per ~70 minutes) to detect rollovers. Uses interrupt-disable briefly when reading.

## Project Structure

```
├── include/SystemChrono/  # Public headers (library API)
│   ├── Config.h          # Configuration struct (reserved)
│   ├── Status.h          # Error types
│   ├── SystemChrono.h    # Main API header
│   └── Version.h         # Auto-generated version info
├── src/                  # Implementation
│   └── SystemChrono.cpp
├── examples/
│   ├── 01_basic_bringup_cli/  # CLI demo
│   └── common/           # Shared example utilities
├── library.json          # PlatformIO library metadata
└── platformio.ini        # Build environments
```

## API Documentation

Doxygen configuration is provided in `Doxyfile`. Generate local API docs with:

```bash
doxygen Doxyfile
```

Generated HTML is written under `docs/doxygen/html`.

## Versioning Policy

This project follows [Semantic Versioning 2.0.0](https://semver.org/):

- **MAJOR:** Breaking API changes
- **MINOR:** New features, backward compatible
- **PATCH:** Bug fixes, backward compatible

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

## License

This project is licensed under the MIT License - see [LICENSE](LICENSE) for details.

## See Also

- [CHANGELOG.md](CHANGELOG.md) - Version history
- [SECURITY.md](SECURITY.md) - Security policy
- `AGENTS.md` - AI agent guidelines
