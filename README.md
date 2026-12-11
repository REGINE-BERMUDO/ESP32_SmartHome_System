# ESP32 Smart Home Automation System

BCA152 final project: a two-node IoT system using ESP32 DevKit V1, ESP-IDF, PlatformIO and ESP RainMaker. The system addresses remote appliance control and environmental monitoring through event-driven cloud automation.

## Features

- Smart Plug: GPIO26 active-low relay, remote Power control, scheduling (Asia/Manila), Welcome Home and Goodnight scenes.
- Multisensor: DHT11 temperature/humidity, interrupt-driven digital LDR BRIGHT/DARK detection, SSD1306 128x64 OLED.
- Cloud integration: Wi-Fi/BLE provisioning, MQTT connectivity, cross-device DARK/BRIGHT automation.
- Native RainMaker OTA support for both devices, baseline firmware version 1.0.0, distinct project identities, rollback-enabled configuration.

```mermaid
flowchart LR
  S[DHT11 + LDR] --> M[Multisensor]
  M --> O[OLED]
  M <-->|MQTT| C[ESP RainMaker]
  U[Mobile app] <--> C
  C <-->|MQTT| P[Smart Plug]
  P --> R[Relay]
```

## Repository layout

- firmware/smart_plug — plug firmware and build configuration
- firmware/multisensor — sensor firmware and build configuration
- components/ch9_common — shared AppNode and AppDriver classes
- docs — architecture, setup, OTA, testing and historical evidence

## Build

Use PlatformIO with espressif32@8.0.0 and the existing dependency locks (ESP-IDF 6.1.0, RainMaker 1.16.0). From repository root:

```powershell
pio run -d firmware/smart_plug
pio run -d firmware/multisensor
```

See the setup guide before flashing. Do not commit build products or provisioning credentials.

## Documentation

- [System architecture](docs/system_architecture.md)
- [Hardware setup and safety](docs/hardware_setup.md)
- [Firmware setup](docs/firmware_setup.md)
- [OTA deployment and recovery](docs/ota_guide.md)
- [System testing checklist](docs/system_testing.md)
- [Troubleshooting](docs/troubleshooting.md)
- [Project completion status](docs/project_completion.md)
- Historical tests: [scheduling](docs/scheduling_tests.md), [scenes](docs/scenes_tests.md), [automation](docs/automation_tests.md)

## Validation status

Existing historical scheduling, scenes and cross-device automation tests passed. New OTA code/configuration and reporting improvements are implemented and statically reviewed; compilation, OTA deployment and physical regression tests are pending. The digital LDR does not measure lux, and the commanded relay state is not contact feedback. Use low-voltage demonstration loads only; do not connect exposed AC mains to a breadboard.

## Reference

Based on Chapter 9 of *Developing IoT Projects with ESP32*, 2nd Edition, adapted for this hardware: [reference project](https://github.com/PacktPublishing/Developing-IoT-Projects-with-ESP32-2nd-edition/tree/main/ch9).
