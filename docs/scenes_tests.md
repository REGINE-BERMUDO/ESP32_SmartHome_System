# Smart Plug Scenes Tests

## Test 01 — Welcome Home Scene

- Date: December 11, 2026
- Scene Name: Welcome Home
- Target Device: Smart Plug
- Initial State: OFF
- Configured Action: Power ON
- Expected State: ON
- Actual State: ON
- Result: PASS

### Serial Monitor Evidence

```text
I (16186) esp_rmaker_param: Received params: {"Scenes":{"Scenes":[{"id":"F1BW","operation":"activate"}]}}
I (16196) esp_rmaker_param: Received params: {"Plug":{"Power":true}}
I (16206) smart_plug: Plug: ON
I (16206) esp_rmaker_param: Reporting params: {"Plug":{"Power":true}}
```

### Test Procedure

1. Set the Smart Plug to OFF.
2. Create the Welcome Home scene in ESP RainMaker.
3. Configure the Smart Plug power action to ON.
4. Activate the scene.
5. Verify the physical relay and mobile application power status.

### Conclusion

The Welcome Home scene successfully activated the Smart Plug using the native ESP RainMaker Scenes service. The relay switched ON, and the mobile application displayed the correct power state without manually operating the device's power switch.