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