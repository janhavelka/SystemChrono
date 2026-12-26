# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Native ESP-IDF component and CLI for ESP32-S2 and ESP32-S3. The component
  uses `esp_timer_get_time()` and the existing caller-buffer formatters.
- CLI commands `version`, `info`, `status` and `config` for build metadata,
  clock selection, formatting capacity and timer state.
- `Status::Ok()`, `Status::Error(...)`, free `Error(...)` and
  `Status::inProgress()` helpers.
- Host regression tests in GNU C++11 and strict C++17 for clock selection,
  interrupt state, rollover, formatting and elapsed timer arithmetic.
- CI checks generated files, the native example contract and CLI command
  parity, then builds both frameworks for both targets.
- Doxygen API reference configuration and a [native integration guide](docs/IDF_PORT.md).

### Changed

- Arduino and native IDF examples use fixed buffers. Arduino `String`
  formatters remain available only in Arduino builds.
- Documented signed truncation after millisecond and second adjustments.
  Timer copies now reuse the compound operators for saturating arithmetic.
- PlatformIO pins `espressif32@7.0.1` and shares board settings between
  development and CLI environments.
- `scripts/generate_version.py` supports `sync`, `check`, `bump` and `set`.
  It synchronizes `Version.h`, the IDF manifest version and the Doxygen
  project number from `library.json`. PlatformIO adds build and Git metadata
  to project sources only, avoiding framework rebuilds for timestamp changes.
- Updated project ownership and contact metadata.

### Fixed

- Integer offsets return adjusted copies without ambiguous overloads.
  Pointers to the original signed member operators still work with `auto`.
- AVR clock reads restore the caller's interrupt state. Other generic Arduino
  cores leave masking to the caller, who must serialize all clock readers.
- Arduino firmware builds exclude host tests and the native example.
- The native CLI reports formatting failures from `stamp`, `since` and the
  heartbeat. Its component no longer exports unused include directories.
- Failed Git status queries report `unknown` instead of `clean`.

### Removed

- Unused example pin definitions, logging helpers and global measurement
  timers.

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
