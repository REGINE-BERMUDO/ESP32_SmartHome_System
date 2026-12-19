# HomeSync Automation Tests

## Video evidence

**[Watch or download the ESP RainMaker automation demonstration](videos/rainmaker-automation-demo-2026-12-14.mp4)** · MP4 · approximately 22 seconds.

Original supplied file: `PXL_20261214_181900253~2.mp4`. This recording is
additional visual evidence; the December 11 procedures and serial logs
below retain their original dates and scope.

| Video timestamp | Visible evidence |
| --- | --- |
| 00:00 | RainMaker My Devices lists Plug and Multisensor alongside the two powered ESP32 boards, OLED and relay module. |
| Around 00:05 | The sensor is covered; the OLED reads DARK, a Dark Detection success notification appears, the Plug tile shows ON and the relay indicator is illuminated. |
| Around 00:07 | The sensor is uncovered; the OLED reads BRIGHT, a Light Detection success notification appears, the Plug tile shows OFF and the relay indicator is off. |
| 00:17–00:20 | Close-ups show DARK changing to BRIGHT; temperature and humidity remain visible on the OLED. |

Repeated cover/uncover actions show both automation directions. Notification
banners can remain on screen after another light change, so a banner alone
should not be treated as the instantaneous sensor state. The recording
does not include synchronized serial logs, an exact firmware revision,
relay contact measurements or a connected load test.

## Test 01 — Dark Detection

- Date: December 11, 2026
- Automation Name: Dark Detection
- Trigger Device: Multisensor
- Trigger Parameter: Light Status
- Trigger Condition: DARK
- Target Device: Smart Plug
- Configured Action: Power ON
- Initial State: OFF
- Expected State: ON
- Actual Reported State: ON
- Result: PASS

### Test Procedure

1. Connect both ESP32 devices to RainMaker.
2. Expose the LDR to light.
3. Set the Smart Plug to OFF.
4. Cover the LDR to trigger the DARK condition.
5. Observe the automatic Smart Plug response.
6. Verify the RainMaker notification and serial monitor output.

### Serial Monitor Evidence

```text
I (122086) smart_plug: Plug: OFF
I (124746) esp_rmaker_param: Received params: {"Plug":{"Power":true}}
I (124746) smart_plug: Plug: ON
I (124756) esp_rmaker_param: Reporting params: {"Plug":{"Power":true}}
```

### Application Evidence

RainMaker notification:

Automation: Dark Detection  
Successfully executed action for device: Plug.

### Conclusion

The Dark Detection automation successfully integrated the Multisensor and Smart Plug ESP32 devices through ESP RainMaker. The reported DARK condition triggered the Smart Plug ON command without requiring additional firmware modifications or polling loops. The existing event-driven relay callback handled the automatic command.


## Test 02 — Light Detection

- Date: December 11, 2026
- Automation Name: Light Detection
- Trigger Device: Multisensor
- Trigger Parameter: Light Status
- Trigger Condition: BRIGHT
- Target Device: Smart Plug
- Configured Action: Power OFF
- Initial State: ON
- Expected State: OFF
- Actual Reported State: OFF
- Result: PASS

### Multisensor Serial Monitor Evidence

```text
I (18760) multisensor: Light status: BRIGHT
I (18760) esp_rmaker_param: Reporting params: {"Multisensor":{"Light Status":"BRIGHT"}}
I (18760) multisensor: Light status reported to RainMaker: BRIGHT
```

### Smart Plug Serial Monitor Evidence

```text
I (29346) esp_rmaker_param: Received params: {"Plug":{"Power":false}}
I (29346) esp_rmaker_param: Found 1 params in write request for Plug
I (29356) smart_plug: Plug: OFF
I (29356) esp_rmaker_param: Reporting params: {"Plug":{"Power":false}}
```

### Application Evidence

RainMaker notification:

Automation: Light Detection  
Successfully executed action for device: Plug.

### Conclusion

The Light Detection automation successfully triggered the Smart Plug OFF command when the Multisensor reported a BRIGHT condition.

## Test 03 — Combined Cross-Device Automation

| Sensor Condition | Expected Action | Actual Reported Action | Result |
|---|---|---|---|
| DARK | Smart Plug ON | Smart Plug ON | PASS |
| BRIGHT | Smart Plug OFF | Smart Plug OFF | PASS |

Both automation rules were enabled simultaneously. The Multisensor successfully reported changes in light conditions, and ESP RainMaker executed the corresponding Smart Plug power commands.

## Overall Automation Validation

HomeSync successfully integrated two independent ESP32 nodes using cloud-based parameter automation. Both DARK and BRIGHT conditions triggered their corresponding power actions without additional firmware modifications or continuous light sensor polling.

Temperature and humidity reporting remained operational during the automation test.

The system maintains its event-driven architecture for light detection and relay control.
