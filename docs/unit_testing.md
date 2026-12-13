# ESP32 unit testing

On December 13, 2026, both Unity 2.6.1 test suites built successfully for
PlatformIO's `esp32dev` environment using ESP-IDF. **Hardware execution is
deferred.** No firmware was uploaded. PlatformIO reported `SKIPPED` for
both suites and ran zero Unity cases.

## Verification results

| Suite | Commit | Build | Test functions in ELF | Unity execution |
| --- | --- | --- | ---: | --- |
| [Multisensor](../firmware/multisensor/test/test_climate/test_main.cpp) | `149e3ad` | PASS | 7 | Skipped |
| [Smart plug](../firmware/smart_plug/test/test_relay/test_main.cpp) | `6286983` | PASS | 2 | Skipped |

The Xtensa compiler also verified all nine expected values in a separate,
one-time check using C++ `static_assert` expressions. The build commands
below do not repeat that check. The ELF symbol tables confirmed that all
nine test functions were linked into their respective binaries.

## Test cases

[validClimate](../firmware/multisensor/include/Climate.hpp) accepts
temperatures from 0 to 50 °C and relative humidity from 20 to 90%, inclusive.

| Case | Temperature (°C) | Relative humidity (%) | Expected |
| --- | ---: | ---: | --- |
| Typical reading | 25 | 55 | Accept |
| Lower limits | 0 | 20 | Accept |
| Upper limits | 50 | 90 | Accept |
| Temperature below minimum | -0.1 | 55 | Reject |
| Temperature above maximum | 50.1 | 55 | Reject |
| Humidity below minimum | 25 | 19.9 | Reject |
| Humidity above maximum | 25 | 90.1 | Reject |

[relayLevel](../firmware/smart_plug/include/Relay.hpp) maps the requested
power state to the active-low relay's GPIO output level.

| Requested power | Expected return value |
| --- | --- |
| ON | 0 (LOW) |
| OFF | 1 (HIGH) |

These cases cover input validation and GPIO level selection. They do not
verify sensor communication, physical relay switching or cloud reporting.

## Rebuild without hardware

Run both commands from the repository root in the PlatformIO Core CLI.

```powershell
pio test -d firmware/multisensor --without-uploading --without-testing
pio test -d firmware/smart_plug --without-uploading --without-testing
```

Each command should exit with code 0. The final `SKIPPED` status is
expected because these commands disable upload and execution.

## Pending hardware verification

When hardware testing resumes, record the board, firmware revision,
execution date and Unity pass/fail counts for each suite. Uploading a
test binary replaces the application on that board. Restore the matching
application firmware after testing.
