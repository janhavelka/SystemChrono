# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Fixed
- Timer addition and subtraction now accept integer literals and 32-bit
  offsets without ambiguity. Pointers to the original signed member operators
  still work with `auto`.
- All PlatformIO environments exclude host tests and the native IDF example
  from Arduino firmware builds.
- Arduino AVR clock reads restore the incoming interrupt state. Other generic
  Arduino builds leave the mask untouched and require callers to serialize
  access to the shared wrap tracker.

### Changed
- Clarified how millisecond and second timers truncate signed fractions after
  adjustments. The rounding behavior is unchanged.
- `scripts/generate_version.py` now has `sync`, read-only `check` and
  `bump`/`set` commands. `Version.h`, `idf_component.yml` and the Doxygen
  `PROJECT_NUMBER` are generated deterministically from `library.json`; the
  PlatformIO pre-script no longer rewrites tracked files on every build and
  passes build date/time and Git identity as compile definitions instead.
  `BUILD_DATE`, `BUILD_TIME`, `BUILD_TIMESTAMP`, `GIT_COMMIT`, `GIT_STATUS` and
  `VERSION_FULL` remain available; without the definitions they fall back to
  `__DATE__`/`__TIME__` and `"unknown"`. CI runs `generate_version.py check`.
- Stop recompiling the Arduino framework on every PlatformIO build:
  `generate_version.py` also runs as a `post:` script and adds the build time
  and commit to project sources only. Without the `post:` entry it warns and
  keeps the old global defines.

### Added
- Host regression tests for timer arithmetic, signed rounding, clock selection,
  interrupt handling and rollover in GNU C++11 and strict C++17, also run in CI.
- [Audit review](docs/audit-review-2026-12-26.md) covering the three timer
  findings and the [ESP-IDF readiness findings](docs/IDF_PORT_IMPLEMENTATION.md#audit-resolution),
  with an [implementation prompt](docs/prompts/01-fix-timer-audit-findings.md) for the timer corrections.
- CI now builds both Arduino and native ESP-IDF examples for ESP32-S2/S3,
  checks the ESP-IDF example contract, and runs on every branch push or manually.
- Doxygen configuration for generated API documentation.
- README instructions for local API documentation generation.
- `Status::Ok()`, `Status::Error(...)`, free `Error(...)`, and
  `Status::inProgress()` helpers.
- CLI `version`, `info`, `status`, and `config` diagnostics for build metadata,
  timer state, time source, and static formatting settings.
- ESP-IDF component metadata and a native `examples/espidf_basic` app.
- Pure ESP-IDF support through `esp_timer_get_time()` and allocation-free
  formatting APIs.
- ESP-IDF port implementation notes.
- Native ESP-IDF example contract checker that rejects Arduino compatibility
  facades and enforces the fixed-buffer `app_main` CLI surface.

### Changed
- Unified author, copyright and contact metadata: THYMOS Solution s.r.o.,
  Jan Havelka, info@thymos.cz.
- Clarified agent ownership, one branch per promptset, and automatic commit/push of verified work chunks.
- Pin the Arduino PlatformIO platform to `espressif32@7.0.1` so local and CI
  builds cannot silently select a different cached platform fork.
- Maintainer metadata now uses the project contact address instead of a placeholder email.
- README now keeps the AGENTS reference as plain text so generated API docs do
  not try to resolve it as an API page.
- Public headers no longer require Arduino unless compiling Arduino-only
  `String` wrappers.
- PlatformIO metadata now declares ESP-IDF framework compatibility.
- `examples/espidf_basic` now uses native ESP-IDF console glue instead of
  including the Arduino-shaped CLI through a compatibility facade.

## [1.2.0] - 2026-03-01

### Added
- CLI commands `stamp` / `since` demonstrating `microsSince()`, `millisSince()`, `secondsSince()`.
- CLI command `uptime` demonstrating `ElapsedSeconds64` and `formatTime()` (String variant).

### Changed
- Unified bringup CLI and shared log output style for consistent diagnostics across repositories.
- Refreshed version metadata export in public headers.
- Heartbeat log now includes uptime seconds from `ElapsedSeconds64`.

## [1.1.0] - 2026-02-10

Includes earlier development work first published in this release.

### Changed
- Restructured from porting_library to template structure
- Renamed classes to PascalCase: `ElapsedMicros64`, `ElapsedMillis64`, `ElapsedSeconds64`
- Added lowercase aliases for backward compatibility
- Renamed `Stopwatch::running()` to `Stopwatch::isRunning()` for consistency
- Added comprehensive Doxygen documentation
- Updated LICENSE copyright notice

### Added
- Allocation-free formatting APIs: `formatTimeTo()` and `formatNowTo()`
- `TIME_FORMAT_BUFFER_SIZE` constant for deterministic caller buffer sizing
- Initial library implementation
- 64-bit time accessors: `micros64()`, `millis64()`, `seconds64()`
- Elapsed helpers: `microsSince()`, `millisSince()`, `secondsSince()`
- Elapsed timer classes: `elapsedMicros64`, `elapsedMillis64`, `elapsedSeconds64`
- `Stopwatch` class with start/stop/resume/reset
- Human-readable formatting: `formatTime()`, `formatNow()`
- ESP32 optimized using `esp_timer_get_time()`
- Generic Arduino support with wrap-tracked `micros()`

### Fixed
- Eliminated undefined signed-overflow behavior in elapsed timer arithmetic via saturating math
- Hardened time formatting for extreme negative values (including `INT64_MIN`)
- Fixed PlatformIO pre-build version generation so `Version.h` is created during builds
- Minor documentation updates

[Unreleased]: https://github.com/janhavelka/SystemChrono/compare/v1.2.0...HEAD
[1.2.0]: https://github.com/janhavelka/SystemChrono/compare/v1.1.0...v1.2.0
[1.1.0]: https://github.com/janhavelka/SystemChrono/releases/tag/v1.1.0
