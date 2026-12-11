# Troubleshooting

| Symptom | Checks |
|---|---|
| Build fails | Confirm PlatformIO platform, IDF and locked components; inspect first compiler/linker error; do not upgrade blindly. |
| OTA symbol unresolved | Verify RainMaker 1.16.0 and esp_rmaker_core.h; use locked dependency manifests. |
| Firmware too large | Compare application binary against 1,900,544-byte slot; investigate size before changing partitions. |
| Device not online | Check 2.4 GHz Wi-Fi, provisioning and MQTT event logs; allow reconnect. |
| MQTT publish error | API success does not prove delivery. Check app values, RainMaker logs, connection and message budget. Climate attempts occur at 6-second intervals; actual quota is deployment-specific. |
| Wrong plug behavior | Verify GPIO26 active-low wiring and relay supply with low-voltage load; reported Power is not contact feedback. |
| DHT11 invalid | Check GPIO17, power, ground, pull-up and accepted range (0–50 C, 20–90% RH); last good display value can remain. |
| LDR reversed or unstable | Verify digital output and threshold; GPIO34 has no internal pulls; check 100 ms debounce. |
| Light cloud status stale | Check MQTT reconnect and valid climate readings; cached light is included in next climate report. |
| OLED blank | Check address 0x3C, SDA21/SCL22, 3.3 V supply, pull-ups and I2C logs. |
| Scene/schedule not triggered | Check node online status, Asia/Manila timezone, configuration and conflicting rules. |
| OTA job rejected | Confirm target node, permission, matching project name, different version, valid image and TLS. |
| OTA fails or loops | Inspect status/serial logs, rollback bootloader and network; use known-good USB recovery if needed. |

Do not publish provisioning secrets in issues or logs. Disconnect loads before recovery. See ota_guide.md for details.
