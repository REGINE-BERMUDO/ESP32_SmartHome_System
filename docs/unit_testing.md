# On-board Unity test results

Recorded on December 14, 2026 from the user's pasted PlatformIO terminal
output. Both suites built, uploaded and executed on ESP32 boards.
All nine cases passed.

The commands used the separate .pio/unit-tests checkout of
test/static-analysis-and-unit-testing at 5f95077. These results apply to
that test snapshot. They do not certify every later change on main.

| Board | Port | Environment | Suite | Passed | Failed | Reported duration |
| --- | --- | --- | --- | ---: | ---: | --- |
| Multisensor | COM23 | esp32dev | test_climate | 7 | 0 | 00:12:47.981 |
| Smart Plug | COM4 | esp32dev | test_relay | 2 | 0 | 00:01:00.452 |
| Total | | | | 9 | 0 | |

Durations are PlatformIO's complete suite durations, including build and
upload work. They are not individual assertion execution times.
The multisensor log identifies Unity 2.6.1.

## Multisensor evidence

Executed command from the repository root.

```powershell
pio test -d .pio/unit-tests/firmware/multisensor --upload-port COM23 --test-port COM23
```

```text
test/test_climate/test_main.cpp:45: test_accepts_typical_reading        [PASSED]
test/test_climate/test_main.cpp:46: test_accepts_lower_limits   [PASSED]
test/test_climate/test_main.cpp:47: test_accepts_upper_limits   [PASSED]
test/test_climate/test_main.cpp:48: test_rejects_low_temperature        [PASSED]
test/test_climate/test_main.cpp:49: test_rejects_high_temperature       [PASSED]
test/test_climate/test_main.cpp:50: test_rejects_low_humidity   [PASSED]
test/test_climate/test_main.cpp:51: test_rejects_high_humidity  [PASSED]
esp32dev:test_climate [PASSED] Took 767.98 seconds
7 test cases: 7 succeeded in 00:12:47.981
```

The cases verify acceptance of typical readings and inclusive limits of
0–50 °C and 20–90% relative humidity, and rejection of readings just outside
each limit.

## Smart Plug evidence

```powershell
pio test -d .pio/unit-tests/firmware/smart_plug --upload-port COM4 --test-port COM4
```

```text
test/test_relay/test_main.cpp:20: test_power_on_drives_low      [PASSED]
test/test_relay/test_main.cpp:21: test_power_off_drives_high    [PASSED]
esp32dev:test_relay [PASSED] Took 60.45 seconds
2 test cases: 2 succeeded in 00:01:00.452
```

These cases verify the relayLevel function's return values for ON and OFF.
They do not drive GPIO26 or verify physical relay switching.
The climate cases exercise validation logic with supplied inputs rather
than reading the physical DHT11 during each assertion.

## Scope and remaining checks

The build emitted ESP-IDF dependency notes about invalid boolean defaults.
They did not prevent the successful runs shown above.

The earlier December 13 builds reported SKIPPED because execution was
disabled. The new user-supplied results establish successful hardware
execution for both suites.

Application restoration after testing is not established by these logs.
To restore the normal applications, close serial monitors and upload the
corresponding application from main using the confirmed board ports.
Physical relay behavior, sensor communication, OLED appearance, cloud
automation, Alexa and OTA require their own functional test evidence.
