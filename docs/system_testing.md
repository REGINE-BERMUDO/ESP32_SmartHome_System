# System testing and validation

Serial verification from December 14, 2026 is recorded in
[Hardware serial verification](hardware_test_results.md). Both boards
booted after verified USB uploads, connected to MQTT and continued past
the OTA startup check during the recorded observation windows. The
multisensor reported climate and light data, and the Smart Plug logged
ON/OFF callbacks. Subsequently supplied terminal output confirms all
[nine on-board Unity cases passed](unit_testing.md). Physical relay
operation remains awaiting evidence.

Historical evidence is retained unchanged in [scheduling](scheduling_tests.md), [scenes](scenes_tests.md), and [automation](automation_tests.md). PASS applies to the tested historical firmware only; it does not certify the new OTA-enabled images.

Status vocabulary: PASS = recorded actual test evidence; IMPLEMENTED = code present; BUILD VERIFIED = successful actual compilation/linking; STATICALLY REVIEWED = reviewed without execution; PENDING HARDWARE TEST = requires physical devices; BLOCKED = unavailable prerequisite.

## Ordered validation checklist

OTA update delivery, reboot and reporting of the new firmware version on
both nodes are **PASS (user-confirmed)**. Exact tested versions and OTA job
logs were not supplied. This confirmation does not cover rollback/recovery
or a complete post-OTA functional regression.

Use low-voltage loads only, with the two boards separately identifiable. Record firmware versions, commit, serial evidence, observed physical behavior and application status. Do not attach exposed mains to a breadboard.

| # | Test | Expected result | Historical evidence | New build status |
|---|---|---|---|---|
| 1 | Build both projects | Compiler/linker success; binary fits 0x1D0000 slot | Successful builds and uploads recorded in hardware_test_results.md | BUILD VERIFIED |
| 2 | USB flash baseline and boot | Correct project/version; no crash; plug initially OFF | Not established here | PENDING HARDWARE TEST |
| 3 | Relay ON/OFF | Low-voltage load follows commanded state; active LOW | Scene tests | PENDING HARDWARE TEST |
| 4 | Wi-Fi and provisioning | Existing configuration retained; first-time BLE provisioning works on a test node | Not established here | PENDING HARDWARE TEST |
| 5 | MQTT connection and reconnection | Both nodes reconnect after network interruption | Prior user-reported success | PENDING HARDWARE TEST |
| 6 | DHT11 temperature and humidity | Plausible readings; invalid readings rejected | Automation document notes continued reporting | PENDING HARDWARE TEST |
| 7 | OLED | Correct climate and light display; no corruption | Not established here | PENDING HARDWARE TEST |
| 8 | LDR DARK and BRIGHT | GPIO34 HIGH=DARK, LOW=BRIGHT; no continuous polling | automation_tests.md | PENDING HARDWARE TEST |
| 9 | Initial light and cloud synchronization | Startup state visible; subsequent reports match display; recover after reconnect | Not established here | PENDING HARDWARE TEST |
| 10 | Scheduled ON/OFF | Correct one-time actions in Asia/Manila | PASS (scheduling_tests.md) | PENDING HARDWARE TEST |
| 11 | Welcome Home / Goodnight | Correct ON/OFF actions | PASS (scenes_tests.md) | PENDING HARDWARE TEST |
| 12 | DARK/BRIGHT automation | DARK turns plug ON, BRIGHT turns it OFF; both rules enabled | PASS (automation_tests.md) | PENDING HARDWARE TEST |
| 13 | Smart Plug OTA update | Firmware received wirelessly through RainMaker; reboot reports new firmware version | User confirmed all listed checks passed; exact versions/logs not supplied | PASS (user-confirmed) |
| 14 | Multisensor OTA update | Firmware received wirelessly through RainMaker; reboot reports new firmware version | User confirmed all listed checks passed; exact versions/logs not supplied | PASS (user-confirmed) |
| 15 | Wrong-project / same-version image rejection | Job rejected; running firmware unchanged; only in authorized controlled test environment | None | PENDING HARDWARE TEST |
| 16 | Rollback / USB recovery | Known-good firmware recovered; no loss of provisioning during normal recovery | None | PENDING HARDWARE TEST |
| 17 | Post-OTA regression | Repeat tests 2–12 on upgraded versions | None | PENDING HARDWARE TEST |
| 18 | Power interruption | Safe relay startup; both nodes recover; verify actual contacts | None | PENDING HARDWARE TEST |
| 19 | Network interruption | Reconnect without reboot loop; latest sensor values eventually synchronize | Prior user-reported success | PENDING HARDWARE TEST |

Perform OTA jobs only after successful build and baseline validation and with authorized dashboard access. Test rollback on a controlled device with a known-good recovery image; do not force a failure on a live load. Log timestamps, exact build/version, expected/actual state and evidence. The default RainMaker rollback diagnostics do not verify physical peripherals.

## Test record template

- Test ID / date:
- Git commit / project / version:
- Preconditions:
- Expected:
- Actual:
- Serial and application evidence:
- Physical observation:
- Result / issue / retest:
