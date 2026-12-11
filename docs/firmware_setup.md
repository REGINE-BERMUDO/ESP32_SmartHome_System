# Firmware setup and build validation

## Environment

PlatformIO, espressif32@8.0.0, esp32dev, ESP-IDF 6.1.0 (dependency lock), ESP RainMaker 1.16.0, C++. The lock files and manifests are authoritative. Shared ch9_common includes rmaker_app_network 1.4.5 and rmaker_common_events 1.2.0. Multisensor additionally declares DHT 1.3.0 and SSD1306 1.1.2. Do not migrate to Arduino or casually regenerate dependency locks.

Install PlatformIO Core or VS Code PlatformIO and open the repository. From the root:

```powershell
pio --version
pio run -d firmware/smart_plug
pio run -d firmware/multisensor
```

If clean builds are needed, use pio run -d <project> -t clean before rebuilding. Inspect generated sdkconfig.esp32dev, particularly rollback and certificate settings; existing generated configuration may override defaults. Back up any local custom configuration before regenerating it. Record compiler/linker results, RAM/flash usage and resolved versions. Each application must fit its 0x1D0000-byte OTA slot; check the actual firmware.bin length. Confirm project/version descriptor and keep binary copies outside tracked source.

## Flash and monitor

Connect one board at a time, identify its serial port with pio device list, then:

```powershell
pio run -d firmware/smart_plug -t upload --upload-port COMx
pio device monitor -d firmware/smart_plug --port COMx -b 115200
```

Replace COMx with the actual port. Repeat using firmware/multisensor for the second board. Normal USB upload is preferred for the first OTA-enabled baseline because the bootloader must also support rollback. Do not routinely erase flash.

Use ESP RainMaker mobile provisioning if needed; keep QR/PoP, Wi-Fi credentials and node identifiers private. Existing provisioned nodes should reconnect without re-pairing. Confirm startup logs and mobile visibility, then follow system_testing.md.

## Build status

Compilation was not run in the assistant environment: PlatformIO and ESP-IDF executables are absent and direct network access for cloning/dependency installation is unavailable. Static source review is not a successful build. Both firmware builds, RAM/flash metrics and binary generation remain pending. Do not treat OTA or new firmware as validated until builds and physical tests pass.
