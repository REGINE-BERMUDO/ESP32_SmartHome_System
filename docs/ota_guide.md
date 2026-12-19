# Native ESP RainMaker OTA guide

**OTA update verification: PASSED (user-confirmed).** The user confirmed
that both ESP32 nodes received firmware wirelessly through RainMaker,
rebooted and reported the new firmware version. Exact tested versions,
OTA job identifiers and supporting logs were not supplied.

The [unit testing and static analysis recording](videos/unit-testing-static-analysis-2026-12-14.mp4)
documents Unity and Cppcheck results and a serial upload; the OTA result
comes from the user's separate confirmation. Rollback/recovery verification
remains outstanding.

Both firmware projects register topic-based OTA after node initialization and before starting the RainMaker agent. RainMaker 1.16.0 declares `esp_rmaker_ota_enable_default(void)` in esp_rmaker_core.h; the implementation selects OTA_USING_TOPICS. See the [component version](https://components.espressif.com/components/espressif/esp_rainmaker/versions/1.16.0) and [RainMaker documentation](https://docs.rainmaker.espressif.com/).

## Preparation

- Use the locked PlatformIO/ESP-IDF versions and preserve the 4 MB partition table. Each app slot is 0x1D0000 (1,900,544 bytes).
- Build baseline 1.0.0 for each device. Confirm project names smart_plug and multisensor and firmware version in build output/application descriptor. Check app binary size against the slot.
- Flash the baseline using USB (including the rollback-enabled bootloader and partition table), without erasing the entire flash. Existing provisioning should survive normal flashing; verify it. Back up any permitted configuration first.
- Generated sdkconfig may override defaults. Inspect effective CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE and certificate bundle settings, and ensure RainMaker skip-project-name, skip-version, skip-secure-version and skip-common-name checks are disabled. Do not bypass TLS verification.
- Check normal startup, relay OFF, sensors and MQTT connectivity before trying OTA.

## Build and identify images

From repository root:

```powershell
pio run -d firmware/smart_plug
pio run -d firmware/multisensor
```

The expected application images are firmware/<device>/.pio/build/esp32dev/firmware.bin. Do not upload a bootloader, partition table, merged image, or the other device's image. Save copies outside tracked source with descriptive names, e.g. smart_plug-1.0.0.bin. For the validation update, change PROJECT_VER in the relevant top-level CMakeLists.txt to 1.0.1, rebuild and inspect the application descriptor (esptool image_info or image-info, depending on installed version). Save as smart_plug-1.0.1.bin or multisensor-1.0.1.bin. Keep project names unchanged. Same-version images are rejected by default; project-name checks are not cryptographic authentication. Never commit generated binaries or credentials.

## Cloud deployment

OTA job management is a privileged RainMaker dashboard/API operation; ordinary mobile app provisioning does not imply permission. Confirm access to the authorized RainMaker deployment and its firmware/OTA job controls. Do not use another person's credentials. If unavailable, request the project administrator to perform the OTA job or use USB for software validation; cloud OTA remains pending.

1. Sign in to the authorized RainMaker dashboard.
2. Identify the exact online target node and its current firmware version; distinguish Smart Plug from Multisensor.
3. In the firmware/OTA management area, upload the matching application binary and create a job targeting only that node. UI labels vary by deployment.
4. Monitor job progress, device serial output, download, image validation, restart, MQTT reconnection and final job status. Keep power and network stable.
5. Verify the new application descriptor/version and run the regression checklist in system_testing.md.
6. Repeat separately for the other device. Do not update both simultaneously during first validation.

## Rollback and recovery

RainMaker's default rollback diagnostics include MQTT connectivity and a timeout; they do not prove that the relay contacts, OLED or sensors work. A rollback-capable bootloader is required. Keep a known-good baseline, and never enable test-only forced rollback in deployed firmware. Do not manually mark an image valid before RainMaker's diagnostics. If an update fails, inspect serial logs and dashboard status; determine whether the old image boots. If neither image boots reliably, disconnect the relay load, connect USB, select the correct board/port and flash a known-good build including bootloader/partition table as appropriate:

```powershell
pio run -d firmware/smart_plug -t upload
# OR
pio run -d firmware/multisensor -t upload
```

Do not erase all flash as a routine recovery step; that can destroy provisioning or factory data. Verify relay startup safety and all existing features after recovery.

Status: OTA implemented; wireless delivery, reboot and reporting of the new firmware version PASSED on both nodes, as confirmed by the user. Application build and size evidence is recorded in the [README](../README.md#application-builds). Rollback/recovery testing remains outstanding.
