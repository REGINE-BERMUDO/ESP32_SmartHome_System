# Hardware serial verification

Recorded on December 14, 2026 from serial output observed during this session.
These results cover the checks listed below. Physical observations and
on-board Unity test results require their own evidence.

## Boards and flashed firmware

| Board | Port | Reported project | Version | Observed ELF hash prefix |
| --- | --- | --- | --- | --- |
| Smart Plug | COM4 | smart_plug | 1.0.0 | 62d8f09ae |
| Multisensor | COM23 | multisensor | 1.0.0 | d02c79044 |

These hashes identify the timer-stack-fix images verified after flashing.
Later source changes and later uploads are not certified by these results.
The successful build and upload logs reported image creation and data
hash verification for both boards.

## Confirmed serial checks

| Check | Actual evidence | Result |
| --- | --- | --- |
| Smart Plug boots after upload | Project smart_plug, version 1.0.0, matching ELF prefix | PASS |
| Multisensor boots after upload | Project multisensor, version 1.0.0, matching ELF prefix | PASS |
| Wi-Fi connection | Both boards logged their application connected messages | PASS |
| MQTT connection | Both boards logged MQTT Connected | PASS |
| OLED initialization | Multisensor logged OLED initialized successfully | PASS for initialization |
| DHT11 measurements | Repeated Celsius and humidity readings were logged | PASS for measurement reporting |
| Light status reporting | Multisensor logged BRIGHT and later DARK | PASS for state reporting |
| Smart Plug command handling | Plug: ON and Plug: OFF were logged | PASS for callback execution |
| Startup stability after timer stack increase | No stack overflow or reboot observed in the 60-second Smart Plug and 65-second Multisensor observation windows | PASS for the observed windows |

## Serial excerpts

### Smart Plug on COM4

```text
I (769) app_init: Project name:     smart_plug
I (782) app_init: ELF file SHA256:  62d8f09ae...
I (6637) smart_plug: Smart Plug connected
I (10247) esp_mqtt_glue: MQTT Connected
I (15347) esp_rmaker_ota_using_topics: Fetching OTA details, if any.
I (46617) smart_plug: Plug: ON
I (58797) smart_plug: Plug: OFF
```

### Multisensor on COM23

```text
I (769) app_init: Project name:     multisensor
I (782) app_init: ELF file SHA256:  d02c79044...
I (909) multisensor: OLED initialized successfully
I (4849) multisensor: Multisensor connected
I (4929) multisensor: Temperature: 23.3 C | Humidity: 54.0%
I (5009) multisensor: Light status: BRIGHT
I (8459) esp_mqtt_glue: MQTT Connected
I (13519) esp_rmaker_ota_using_topics: Fetching OTA details, if any.
I (51859) multisensor: Light status: DARK
I (63089) multisensor: Temperature: 23.4 C | Humidity: 53.0%
```

## Further serial observations

During the later static-analysis monitor demonstration, COM23 continued
reporting climate data, including 23.1 C and 52.0% humidity, with a
Reading Time parameter in its cloud-report log. This output came from a
later application revision whose boot hash was not captured in that
monitor window. COM4 repeatedly emitted a Power:false fragment.
That repetition remains unexplained and is not evidence of a successful
physical relay test.

## On-board Unity execution

The user subsequently supplied successful serial test output for both
boards. The Multisensor on COM23 passed all seven climate cases and the
Smart Plug on COM4 passed both relay-mapping cases. See
[On-board Unity test results](unit_testing.md) for the commands, PASS
lines, durations and scope. These are nine successful on-board unit
tests. Physical relay switching still requires separate observation.

The supplied [static analysis results](static_analysis_results.md) also
show both Cppcheck runs passed with six low-severity findings each.

## Checks awaiting evidence

- Physical relay contacts, indicator and connected load following commands.
- OLED readability and absence of flicker during operation.
- New schedule, scene and light-automation regression results.
- Network outage recovery, power interruption, OTA installation and rollback.
- Alexa discovery and voice responses.

Historical scene, schedule and automation records remain available in
their respective test documents. They apply to the firmware tested then.
