# HomeSync: ESP32 Smart Home Automation — System architecture

HomeSync connects two independent ESP32 DevKit V1 nodes through ESP RainMaker. The goal is remote plug control and environmental monitoring with light-triggered automation, without continuous LDR polling.

```mermaid
flowchart LR
  D[DHT11] --> M[Multisensor ESP32]
  L[Digital LDR] --> M
  M --> O[SSD1306 OLED]
  M <-->|Wi-Fi / MQTT| C[ESP RainMaker]
  A[Mobile app] <--> C
  C <-->|Wi-Fi / MQTT| P[Smart Plug ESP32]
  P --> R[Active-low relay]
```

## Firmware structure

```mermaid
classDiagram
  AppNode <|-- PlugNode
  AppNode <|-- MultisensorNode
  class AppNode {
    +init()
    +start()
    +isConnected()
    #defineDevice()
  }
  class AppDriver {
    +init()
    +start()
  }
  class PlugNode {
    #defineDevice()
  }
  class MultisensorNode {
    +reportClimate()
    +reportLightStatus()
    #defineDevice()
  }
```

AppDriver initializes NVS and the network/provisioning stack. AppNode registers RainMaker and MQTT events, creates the node and device, exposes system/timezone services, and starts the agent. Its atomic connectivity flag is updated by event callbacks. The derived nodes register device-specific parameters. Both enable native OTA before starting the agent; the plug additionally enables scheduling and scenes.

## Runtime

- Smart Plug: GPIO26 is configured HIGH before output enable; RainMaker Power writes invoke the relay callback (LOW=ON, HIGH=OFF). This is a commanded state, not relay-contact feedback. Timezone Asia/Manila; Wi-Fi power saving disabled.
- Multisensor: GPIO34 edge interrupts notify ldr_task; a 100 ms notification quiet period debounces changes. The initial notification reads the startup state. sensor_task samples DHT11 every 3 seconds and attempts climate reports at least 6 seconds apart while connected. Invalid values are skipped. OLED updates and shared cloud state use separate mutexes; the tasks do not hold both at once.
- RainMaker: MQTT connectivity is event-driven. Light Status is a string (BRIGHT/DARK); Temperature and Humidity are read-only numeric values. Light changes while disconnected are cached; the next connected valid climate report includes cached light. If DHT11 remains invalid, that resynchronization can be delayed. API success is not cloud acknowledgment.
- Cloud automation: DARK triggers Power ON; BRIGHT triggers Power OFF. Welcome Home and Goodnight scenes issue predefined Power commands. Scheduling uses the plug's local time service. These rules are configured in RainMaker, not hardcoded in firmware.

## Limitations

OTA rollback's default connectivity diagnostics do not verify physical components. A digital LDR cannot measure lux or percentage. The relay has no contact feedback. The last good OLED climate values can remain visible after a sensor error. Cloud message quota, outages, and conflicting automation/schedule actions may affect behavior. See system_testing.md and troubleshooting.md.
