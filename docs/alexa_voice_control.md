# Alexa voice control through ESP RainMaker

This extends the Smart Home lab's Alexa exercise on printed pages 423–425
(PDF pages 45–47). It uses the existing ESP RainMaker skill and account
linking. The ESP32 receives the command through RainMaker.

## Firmware readiness

The smart plug already registers the standard `esp.device.plug` device
type and a writable `esp.param.power` boolean as its primary parameter.
Alexa power commands use the same callback as manual RainMaker commands.
The callback drives GPIO26 LOW for ON and HIGH for OFF, then reports
the requested state to RainMaker. No Alexa SDK or microphone is required
on the ESP32 for this integration.

For sensor readings, the multisensor now declares the standard temperature
sensor device type. After flashing the updated firmware and rediscovering
devices, test “Alexa, what is the temperature of Multisensor?”
The supplied video below shows an Alexa app temperature response to
“Read the temperature for multi-sensor”. The discovery process and the
exact alternative query above are not shown.

To hear humidity or both readings together, use the
[Lab Climate custom skill](../integrations/alexa_climate/README.md).
It includes the Alexa model, Lambda handler, deployment template and setup
steps. Link the existing RainMaker skill for plug control and native
temperature discovery. Deploy Lab Climate separately for the
“Alexa, ask lab climate for the humidity” command.

## Link the accounts

1. Confirm that the Smart Plug is online in ESP RainMaker and responds to
   its manual Power control.
2. Install the Amazon Alexa application and sign in to your Amazon account.
3. In ESP RainMaker, open **Settings → Voice Services → Amazon Alexa**.
4. Follow the account-linking wizard. Use the RainMaker account that owns
   the plug and the intended Amazon account.
5. Alternatively, open **Skills & Games** in Alexa, search for
   **ESP RainMaker**, select **Enable to Use**, and link that RainMaker account.
6. Allow Alexa to discover devices. Open the discovered **Plug** device
   and test its power button.
7. Use its discovered name when speaking. If you rename it in Alexa to
   **Lab Plug**, use that name in the commands below.

Account linking requires the user's sign-in and consent in the applications.
Menu wording and skill availability can vary with the application and account region.

## Voice commands and verification

Use Alexa's voice input where available, or a supported Alexa device.

| Command | Expected COM4 log | Expected physical result |
| --- | --- | --- |
| Alexa, turn on Lab Plug | `smart_plug: Plug: ON` | Relay activates |
| Alexa, turn off Lab Plug | `smart_plug: Plug: OFF` | Relay deactivates |

If the discovered device is still called Plug, say “turn on Plug” or
“turn off Plug”.

From the repository root, open the smart plug monitor.

```powershell
pio device monitor --port COM4 --baud 115200
```

COM4 is the last confirmed smart plug port. Verify it if USB assignments
have changed. Wait for MQTT to connect, then issue each voice command.
Record both the serial message and the relay's physical response.
Successful command acknowledgement does not confirm contact movement,
because this project has no relay contact feedback.

If it fails, test the Alexa app's power button and the RainMaker app's
power button separately. If RainMaker works but Alexa fails, check account
linking, device discovery, the device name and duplicate devices. If neither
works, check the node's MQTT connection and reboot logs first. Both nodes
now specify an 8 KiB FreeRTOS timer stack following the observed timer
service overflows during OTA startup.

## Verification record

Firmware configuration was inspected on December 14, 2026. The supplied
demonstration video records Alexa app plug ON/OFF commands, a temperature
response and relay indicator changes. Account-linking and discovery setup
are not shown; separate Lab Climate deployment is not established.

| Check | Result |
| --- | --- |
| Standard plug and writable Power parameter registered | Verified in source |
| Power parameter assigned as primary | Verified in source |
| Alexa account linked | Setup not shown; app command acknowledgement recorded |
| Plug discovered in Alexa | Discovery process not shown; named plug command recorded |
| Alexa app ON and OFF commands | Recorded; ON acknowledgement and relay indicator changes visible |
| Temperature request | Recorded response: 23.4 °C at approximately 00:24 |
| Relay module indicator follows commands | Recorded ON and OFF states |
| Relay contacts or connected load follows commands | Not established by an indicator alone |

## Video evidence

**[Watch or download the Alexa demonstration](videos/alexa-voice-demo-2026-12-14.mp4)** · MP4 · approximately 38 seconds.

Original supplied file: `PXL_20261214_181934939~2.mp4`. The camera shows
the Alexa app, two powered ESP32 boards, the OLED and a two-channel relay
module together.

| Video timestamp | Visible evidence |
| --- | --- |
| 00:08–00:12 | Alexa displays “Turn on the plug”, replies “Got it”, and the relay indicator becomes illuminated. |
| 00:20–00:24 | Alexa displays “Read the temperature for multi-sensor” and reports 23.4 degrees Celsius; the OLED shows 23.6 °C, 63.0% humidity and BRIGHT. |
| 00:32–00:36 | Alexa displays a turn-off command; the relay indicator is off in the final close-up. |

The video documents the app interaction and indicator states. It does
not show relay contact measurements, load switching, serial callback logs,
account-linking steps or a Lab Climate humidity request. The app and OLED
temperature values are separate observations, not proof of synchronized
samples. The separate custom-skill deployment status is unchanged.

## Official references

- [ESP RainMaker voice assistant usage guide](https://docs.rainmaker.espressif.com/docs/dev/firmware/fw_usage_guides/voice-assistant-usage/)
- [Alexa Skills Kit CLI quick start](https://developer.amazon.com/en-US/docs/alexa/smapi/quick-start-alexa-skills-kit-command-line-interface.html)

The ASK CLI manages custom Alexa skills. This lab uses Espressif's existing
skill, so installing the CLI is optional and does not perform user account linking.
