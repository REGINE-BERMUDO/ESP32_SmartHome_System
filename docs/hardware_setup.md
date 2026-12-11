# Hardware setup

Use two ESP32 DevKit V1 (ESP32-WROOM-32, 4 MB) boards. Disconnect USB and all loads before wiring. The following is the documented project wiring, not a new electrical validation.

## Smart Plug (HL-52S V1.0 two-channel 5 V relay module)

| ESP32 / supply | Relay connection |
|---|---|
| GPIO26 | IN1 |
| VIN (verify 5 V supply) | JD-VCC |
| 3V3 | VCC |
| GND | GND |
| 3V3 | Unused IN2 |

Remove the JD-VCC jumper as in the existing setup. Verify the module's input voltage compatibility, supply current capacity and actual isolation arrangement; do not assume optocoupler isolation from the jumper alone. Active LOW: ON; HIGH: OFF. Firmware initializes GPIO26 HIGH before output mode, but reset-time pin behavior and contact state must be checked physically. Use a low-voltage demonstration load only; never connect exposed AC mains to a breadboard. Mains equipment requires appropriate rated enclosure, protection and qualified electrical installation.

## Multisensor

| Device | Signal | ESP32 |
|---|---|---|
| DHT11 | DATA | GPIO17 |
| DHT11 | VCC / GND | 3V3 / GND |
| Digital LDR | DO | GPIO34 |
| Digital LDR | VCC / GND | 3V3 / GND |
| SSD1306 128x64 | SDA | GPIO21 |
| SSD1306 128x64 | SCL | GPIO22 |
| SSD1306 | VCC / GND | 3V3 / GND |

OLED I2C address 0x3C, external 5.1 kOhm pull-ups to 3.3 V on SDA/SCL. GPIO34 is input-only and has no internal pull-up/down; verify the module drives a valid 3.3 V logic level. LOW=BRIGHT, HIGH=DARK. Check whether the DHT11 module includes a data pull-up. Do not feed 5 V signals into ESP32 GPIO. Use common low-voltage ground as appropriate for this wiring. Adjust the LDR threshold with the module potentiometer, not an assumed analog conversion.

Before flashing, inspect supply polarity, continuity, shorts and pin labels. Do not attach a mains load for lab validation.
