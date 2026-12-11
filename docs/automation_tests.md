# Smart Home Automation Tests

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