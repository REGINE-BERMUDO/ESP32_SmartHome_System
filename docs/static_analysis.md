# ESP32 firmware static analysis

On December 13, 2026, both PlatformIO checks passed with Cppcheck 2.11.
The scans used the configuration committed in `f157069` for the
`esp32dev` environment with ESP-IDF.

## Results

| Firmware | Application source | Shared sources | Defects reported | Exit code | Result |
| --- | --- | --- | ---: | ---: | --- |
| Multisensor | `firmware/multisensor/src/main.cpp` | AppDriver.cpp, AppNode.cpp | 0 | 0 | PASS |
| Smart plug | `firmware/smart_plug/src/main.cpp` | AppDriver.cpp, AppNode.cpp | 0 | 0 | PASS |

Both verbose logs confirmed that Cppcheck scanned the two shared files
under `components/ch9_common/src/` alongside each application.

## Repeat the checks

Open the PlatformIO Core CLI terminal at the repository root. Run each
command separately. No ESP32 board is required.

```powershell
pio check -d firmware/multisensor -v
pio check -d firmware/smart_plug -v
```

For each run, verify that the `Checking` lines list the three source files
shown above. Review any diagnostics and confirm that the summary reports
`PASSED` for `esp32dev`. A missing source file means coverage has changed,
even if the command succeeds.

## Configuration and limitations

Both initial scans stopped at line 586 of the Xtensa GCC 15.2.0 header
`bits/c++config.h`. Cppcheck reported a syntax error while parsing that
header. Both projects now set `check_skip_packages = yes` in their
`platformio.ini` files. This excludes package include paths and limits
analysis of code that depends on definitions from those headers.

The checks enable warning, style, performance and portability diagnostics.
They use `--platform=unix32` to approximate 32-bit data sizes. This generic
model does not capture every ESP32-specific behavior. Unit tests and
hardware tests are still needed to verify runtime behavior.
