# SystemChrono with ESP-IDF

The native component supports `esp32s2` and `esp32s3`. Its manifest requires
ESP-IDF 6.0.1 or later. CI builds both targets with v6.0.1. Use a checkout
containing the root `CMakeLists.txt` and `idf_component.yml`. The published
v1.2.0 tag predates the native component.

## Add the component to an application

Place this repository in `components/SystemChrono` inside your ESP-IDF
project. Alternatively, add the path to the `SystemChrono` directory to
`EXTRA_COMPONENT_DIRS` before including ESP-IDF's `project.cmake`. The
bundled example uses the latter approach.

Declare the dependency in the application component's `CMakeLists.txt`.

```cmake
idf_component_register(
  SRCS "main.cpp"
  PRIV_REQUIRES SystemChrono
)
```

Use `REQUIRES` if a public header of your component exposes SystemChrono
types. The SystemChrono component compiles `src/SystemChrono.cpp`, exports
`include/`, requires `esp_timer` and publishes `SYSTEMCHRONO_PLATFORM_IDF=1`.
The SDK's `ESP_PLATFORM` definition selects the clock implementation.

```cpp
#include <stdio.h>
#include "SystemChrono/SystemChrono.h"

extern "C" void app_main(void) {
  char text[SystemChrono::TIME_FORMAT_BUFFER_SIZE];
  const auto status = SystemChrono::formatNowTo(text, sizeof(text));
  if (status.ok()) {
    puts(text);
  } else {
    puts(status.msg);
  }
}
```

The clock reads `esp_timer_get_time()` directly. Timers, elapsed helpers,
`Stopwatch` and caller-buffer formatters use the same API as Arduino.
The `String` wrappers are Arduino-only. The application owns the console,
FreeRTOS scheduling and synchronization of shared mutable objects.

## Build and exercise the native CLI

Activate ESP-IDF and run the following from the repository root. Choose the
target matching your board. Changing the target reconfigures the example.

```sh
idf.py -C examples/espidf_basic set-target esp32s3 build
idf.py -C examples/espidf_basic -p PORT flash monitor
```

Replace `esp32s3` with `esp32s2` as needed and `PORT` with the device port.
The console reads newline-terminated commands. The Arduino and native CLIs
share the following command names.

| Purpose | Commands |
| --- | --- |
| Diagnostics | `help`, `version`, `info`, `status`, `config` |
| Clock and intervals | `time`, `uptime`, `format`, `stamp`, `since`, `measure` |
| Stopwatch | `start`, `stop`, `resume`, `reset`, `elapsed` |

The native example uses `app_main()`, POSIX stdin, `printf` and a FreeRTOS
delay between polls. Arduino uses `setup()`, `loop()` and `Serial`. The
`measure` command times `esp_rom_delay_us(50)` on IDF and
`delayMicroseconds(50)` on Arduino. Output labels and colors can differ.
The native build defaults to compiler date and time and unknown Git fields.
PlatformIO supplies project build metadata.

## Verification

- `python scripts/check_idf_example_contract.py` checks the native API,
  component dependencies, and help and dispatch names in both CLIs.
- `python scripts/run_host_tests.py` exercises the native clock and fixed
  buffers with a controlled ESP timer and no Arduino include path.
- CI compiles the native example for both targets. For a device check, send
  `time` repeatedly across several heartbeats and verify that the readings
  never decrease. Run `stamp` followed by `since`, then confirm that
  `stop` freezes the stopwatch and `resume` continues from that total.

See the [library guide](../README.md) for timer arithmetic, formatting and
other platform contracts.
