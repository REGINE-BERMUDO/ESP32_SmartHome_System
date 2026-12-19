# User-supplied static analysis results

Recorded on December 14, 2026 from the user's pasted PlatformIO output.
Both Cppcheck runs completed with PASSED status. Each reported zero high,
zero medium and six low-severity style findings.

| Firmware | Environment | High | Medium | Low | Result | Duration |
| --- | --- | ---: | ---: | ---: | --- | --- |
| Multisensor | esp32dev | 0 | 0 | 6 | PASSED | 00:00:00.486 |
| Smart Plug | esp32dev | 0 | 0 | 6 | PASSED | 00:00:00.328 |

The user ran pio check in each project's own directory.

```powershell
pio check -d firmware/multisensor
pio check -d firmware/smart_plug
```

The log identifies espressif32@8.0.0, esp32dev, ESP-IDF and Cppcheck.
It does not include an exact source revision or full analyzer flags.
The local platformio.ini files had uncommitted analysis settings when
this evidence was documented.

## Video evidence

[Watch or download the shared recording](videos/unit-testing-static-analysis-2026-12-14.mp4) (MP4, approximately 1 minute 14 seconds; original file: `PXL_20261214_182135330~3.mp4`).

| Video timestamp | Visible evidence |
| --- | --- |
| Around 00:07 | Smart Plug `pio check` output: Cppcheck PASSED, with 0 high, 0 medium and 6 low findings. |
| Around 00:14 | Multisensor output includes `src/main.cpp:323`, the `defineDevice` unused-function finding and a PASSED summary: 5 shared-component low findings plus 1 application low finding. |

The recording corroborates the severity counts and PASS status in the
pasted logs. It shows terminal output being reviewed and does not identify
an exact source commit or all analyzer options. Run durations can differ
from the pasted-log durations in the table above; those values remain
attributed to the pasted logs. A mistyped `pio chrck` command appears at
the beginning, followed by the corrected `pio check` and its successful result.
The later [Unity results](unit_testing.md#video-evidence) are separate from
the static analysis checks.

**OTA update verification: PASSED (user-confirmed).** Separately from
Cppcheck and this recording, the user confirmed that both nodes received
firmware wirelessly through RainMaker, rebooted and reported the new
firmware version. Rollback/recovery remains unverified. See the [OTA guide](ota_guide.md).

## Findings reported by each scan

| Source | Line | ID | Message |
| --- | ---: | --- | --- |
| components/ch9_common/src/AppDriver.cpp | 11 | unusedFunction | The function init is never used |
| components/ch9_common/src/AppDriver.cpp | 33 | unusedFunction | The function start is never used |
| components/ch9_common/src/AppNode.cpp | 74 | constVariablePointer | Variable name_param can be declared as pointer to const |
| components/ch9_common/src/AppNode.cpp | 26 | unusedFunction | The function init is never used |
| components/ch9_common/src/AppNode.cpp | 133 | unusedFunction | The function start is never used |
| firmware/multisensor/src/main.cpp | 323 | unusedFunction | The function defineDevice is never used; multisensor scan only |
| firmware/smart_plug/src/main.cpp | 29 | unusedFunction | The function defineDevice is never used; smart plug scan only |

Each scan contains five findings in the shared component and one in its
application. Shared-source findings are repeated across scans.

The unusedFunction findings need review in the context of framework entry
points, callbacks and virtual calls. The diagnostic alone does not justify
removing these methods. The pointer-to-const finding is a style suggestion.
All reported findings remain open.

## Relationship to the earlier snapshot

The [earlier analysis snapshot](static_analysis_latest.md) used explicit
warning, style, performance and portability flags with a generic unix32
model. It recorded one low finding per project. This supplied run reports
additional unusedFunction findings. Different analyzer options and context
can produce different results.

Static analysis is performed on the computer. It does not establish
physical hardware behavior or replace the
[on-board Unity results](unit_testing.md).
