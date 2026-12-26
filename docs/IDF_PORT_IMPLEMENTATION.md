# SystemChrono ESP-IDF Port Implementation Notes

Date: 2026-05-19.
Branch: `feature/systemchrono-idf-port`.

## Scope

- Kept the deterministic, allocation-free API surface unchanged for Arduino and
  ESP-IDF callers.
- Removed Arduino from the pure-IDF public header path.
- Kept Arduino `String` convenience wrappers available only in Arduino builds.
- Added ESP-IDF component metadata and a native example that implements the
  same 16 command names as the Arduino CLI in separate source files.

## Files Added

- `CMakeLists.txt`
- `idf_component.yml`
- `examples/espidf_basic/CMakeLists.txt`
- `examples/espidf_basic/main/CMakeLists.txt`
- `examples/espidf_basic/main/main.cpp`
- `scripts/check_idf_example_contract.py`

## Audit Resolution

Rechecked on 2026-12-26 against the [May readiness audit on main](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/docs/IDF_PORT.md#blockers)
and the port at `c638de5`. **No open ESP-IDF build blockers remain from that
list on this branch.** The original findings concerned adding a new framework
to an Arduino-only library.

| Original finding | Verdict at `67d2d25` | Evidence on the port |
| --- | --- | --- |
| 1. Public header requires `Arduino.h` | Confirmed. Including the header without Arduino failed at line 18. | [SystemChrono.h](../include/SystemChrono/SystemChrono.h#L18-L25) gets standard types directly and guards the Arduino include. |
| 2. Implementation rejects non-Arduino builds | Confirmed. Both the top-level rejection and the missing IDF clock branch blocked pure IDF. | [Clock selection](../src/SystemChrono.cpp#L133-L157) handles `ESP_PLATFORM` first. The remaining `#error` applies only to unsupported builds. |
| 3. Arduino `String` blocks compilation and risks allocation | Confirmed type dependency. With only standard types supplied, both `String` declarations failed. A declaration alone allocates nothing. | The [declarations](../include/SystemChrono/SystemChrono.h#L121-L139) and [definitions](../src/SystemChrono.cpp#L235-L248) are Arduino-only. Pure IDF exposes the caller-buffer formatters. |
| 4. Generic wrap tracking uses Arduino primitives | Already guarded by [`#elif defined(ARDUINO)`](https://github.com/janhavelka/SystemChrono/blob/67d2d25c6be80228a6e1b6a2d760c477e16b863f/src/SystemChrono.cpp#L135-L159). Count this as a constraint to preserve. | IDF bypasses the fallback. The [interrupt-state finding](audit-review-2026-12-26.md#1-a-clock-read-can-re-enable-interrupts) concerns generic Arduino callers. |
| 5. Component dependency missing | Confirmed integration gap. There was no root IDF component registration. | [CMakeLists.txt](../CMakeLists.txt) registers the source, exports `include/` and requires `esp_timer`. [idf_component.yml](../idf_component.yml) declares the SDK minimum and targets. |

Two other observations from the audit are also resolved. [Config.h](../include/SystemChrono/Config.h)
and [SystemChrono.h](../include/SystemChrono/SystemChrono.h#L12-L13) now describe
the compiled implementation. [library.json](../library.json) lists both
frameworks. PlatformIO still builds the Arduino examples by design. The
[native example](../examples/espidf_basic/main/main.cpp) uses IDF CMake,
`app_main()`, FreeRTOS delays, POSIX stdin and fixed buffers.

## Remaining Hardware Checks

- Verify repeated `millis64()` monotonicity over FreeRTOS delays on hardware.

## Verification

- [CI at `c638de5`](https://github.com/janhavelka/SystemChrono/actions/runs/48772201971)
  passed validation and both Arduino and native ESP-IDF v6.0.1 builds for S2/S3.
- Host compilation with `ESP_PLATFORM` and an `esp_timer` stub succeeded
  without Arduino on the port. The caller-buffer APIs compiled and the
  Arduino-only names were unavailable as intended.
- `python scripts/check_idf_example_contract.py` and
  `python scripts/generate_version.py check` passed. A separate comparison
  matched all 16 help and dispatch names across the two CLI sources.
