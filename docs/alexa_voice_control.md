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
Live discovery and this spoken query remain unverified.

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

Firmware configuration was inspected on December 14, 2026. Alexa account
linking, discovery and voice commands are pending user setup and testing.
No Alexa hardware or account test is claimed.

| Check | Result |
| --- | --- |
| Standard plug and writable Power parameter registered | Verified in source |
| Power parameter assigned as primary | Verified in source |
| Alexa account linked | Pending |
| Plug discovered in Alexa | Pending |
| Voice ON and OFF commands received | Pending |
| Physical relay follows voice commands | Pending |

## Official references

- [ESP RainMaker voice assistant usage guide](https://docs.rainmaker.espressif.com/docs/dev/firmware/fw_usage_guides/voice-assistant-usage/)
- [Alexa Skills Kit CLI quick start](https://developer.amazon.com/en-US/docs/alexa/smapi/quick-start-alexa-skills-kit-command-line-interface.html)

The ASK CLI manages custom Alexa skills. This lab uses Espressif's existing
skill, so installing the CLI is optional and does not perform user account linking.
