# Smart Plug Scheduling Tests

## Test 01 — Scheduled Power ON

- Date: December 11, 2026
- Scheduled Time: 14:31 PST (UTC+8)
- Timezone: Asia/Manila
- Schedule Name: Smart Plug ON Test
- Schedule Type: One-time
- Initial State: OFF
- Expected State: ON
- Actual Reported State: ON
- Result: PASS

### Serial Monitor Evidence

```text
I (65685) esp_schedule: Starting a timer for 70 seconds for schedule ir4Q
I (135685) esp_schedule: Schedule ir4Q triggered
I (135685) smart_plug: Plug: ON
I (135685) esp_rmaker_param: Reporting params: {"Plug":{"Power":true}}
```

### Conclusion

The ESP32 successfully executed the scheduled ON command using the native ESP RainMaker scheduling service. The existing event-driven relay callback executed automatically, and the mobile application displayed the updated power state without manual intervention.

## Test 02 — Scheduled Power OFF

- Date: December 11, 2026
- Scheduled Time: 14:36 PST (UTC+8)
- Timezone: Asia/Manila
- Schedule Name: Smart Plug OFF Test
- Schedule Type: One-time
- Initial State: ON
- Expected State: OFF
- Actual Reported State: OFF
- Result: PASS

### Serial Monitor Evidence

```text
I (137135) esp_schedule: Schedule C8Cz triggered
I (137135) esp_rmaker_param: Received params: {"Plug":{"Power":false}}
I (137135) smart_plug: Plug: OFF
I (137135) esp_rmaker_param: Reporting params: {"Plug":{"Power":false}}
```

### Conclusion

The ESP32 successfully executed the scheduled OFF command using the native ESP RainMaker scheduling service. The mobile application displayed the updated power state, and the one-time schedule was automatically disabled after execution.

## Overall Scheduling Validation

Both scheduled ON and OFF operations successfully passed testing. The Smart Plug supports time-based automation using the Asia/Manila timezone and the existing event-driven relay control architecture without additional polling loops.