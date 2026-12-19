<div align="center">

![HomeSync: ESP32 Smart Home Automation — Two nodes. One connected home.](docs/assets/homesync-banner.png)

# HomeSync: ESP32 Smart Home Automation

**Monitor the room and switch a plug automatically at dusk.**

[![ESP32 DevKit V1](docs/assets/badges/esp32.svg)](#hardware) [![ESP-IDF 6.1.0](docs/assets/badges/esp-idf.svg)](firmware/multisensor/dependencies.lock) [![PlatformIO esp32dev](docs/assets/badges/platformio.svg)](#setup) [![C++ firmware](docs/assets/badges/firmware.svg)](firmware)

[![ESP RainMaker 1.16.0](docs/assets/badges/rainmaker.svg)](components/ch9_common/idf_component.yml) [![Wi-Fi 2.4 GHz](docs/assets/badges/wifi.svg)](#setup) [![Bluetooth LE provisioning](docs/assets/badges/ble.svg)](#provisioning) [![FreeRTOS with two application tasks](docs/assets/badges/freertos.svg)](#freertos)

[![Two application builds passed](docs/assets/badges/builds.svg)](#application-builds) [Unity 9/9 passed](docs/unit_testing.md) [Cppcheck passed, 6 low per project](docs/static_analysis_results.md) [![OTA update passed](docs/assets/badges/ota.svg)](#ota)

[Overview](#overview) · [Architecture](#architecture) · [FreeRTOS](#freertos) · [Hardware](#hardware) · [Setup](#setup) · [Alexa](#alexa) · [Demo](#demo) · [Verification](#verification) · [Project records](#records) · [References](#references)

</div>

<a id="overview"></a>

## <img src="docs/assets/icons/overview.svg" width="26" height="26" alt=""> Project overview

With both RainMaker rules enabled, cover the light sensor and the Smart Plug turns on. Uncover it and the plug turns off.

HomeSync is a BCA152 project that connects two ESP32 DevKit V1 boards through **ESP RainMaker**. The Multisensor measures room conditions and shows them on an OLED. The Smart Plug drives a relay and accepts commands from a phone, a schedule, a scene or a light automation.

### Motivation

The [Alexa integration](#alexa) adds voice commands for the plug and a custom skill for DHT11 climate readings. Its setup guides and verification status are recorded below.

The best spot to measure daylight may be across the room from the outlet. Splitting the system across two boards lets the sensor sit near a window while the plug stays with the load. A change to the lighting rule only requires editing the automation in RainMaker.

### Features

| Feature | What happens |
| --- | --- |
| Local room display | A 128 × 64 OLED shows temperature, relative humidity and the latest light state. |
| Remote control | The RainMaker app exposes the plug’s `Power` switch and three read-only Multisensor values. |
| Light automation | A digital light sensor triggers a GPIO interrupt. Two RainMaker rules map `DARK` to ON and `BRIGHT` to OFF. |
| Scenes and schedules | **Welcome Home** turns the plug on. **Goodnight** turns it off. Schedules use `Asia/Manila` time. |
| Firmware updates | Each node registers RainMaker over-the-air (OTA) updates with a distinct application name and two firmware slots. |
| Alexa voice integration | The RainMaker skill provides the plug-control path. A separate Lab Climate skill implements temperature and humidity answers with a Celsius display card. Live voice testing remains unconfirmed. |

### Learning objectives

- Trace a light change from a GPIO interrupt through a FreeRTOS task and a cloud rule to the relay output.
- Coordinate two tasks that update one display and share RainMaker parameters.
- Test climate limits and relay polarity independently of the hardware, then check system behavior against serial logs and physical observations.

<a id="architecture"></a>

## <img src="docs/assets/icons/architecture.svg" width="26" height="26" alt=""> System architecture

```mermaid
flowchart LR
    D["DHT11"] --> M["Multisensor<br/>ESP32"]
    L["Digital LDR"] --> M
    M --> O["OLED"]
    M -->|Wi-Fi / MQTT| C["ESP RainMaker<br/>Automation rules"]
    A["Mobile app"] <--> C
    C <-->|Wi-Fi / MQTT| P["Smart Plug<br/>ESP32"]
    P -->|GPIO26| R["Relay IN1"]
    classDef device fill:#191919,stroke:#aaa,color:#fafafa
    class D,L,M,O,C,A,P,R device
    linkStyle default stroke:#888
```

*Figure 1. The OLED updates on the Multisensor. The path from the light sensor to the relay goes through RainMaker.*

### How it works

1. The [Multisensor](firmware/multisensor/src/main.cpp) reads the DHT11 and watches the digital output of a light-dependent resistor (LDR) module. It publishes `Temperature`, `Humidity` and `Light Status`.
2. When `Light Status` matches a configured rule, RainMaker sends a `Power` write to the device named `Plug`.
3. The [Smart Plug](firmware/smart_plug/src/main.cpp) handles the write in `PlugNode::writeCallback`. It sets GPIO26 and requests a report of the new power value. Manual commands, schedules and scenes use the same callback.

Both applications use [AppDriver](components/ch9_common/src/AppDriver.cpp) for nonvolatile storage and network setup. [AppNode](components/ch9_common/src/AppNode.cpp) registers devices, starts RainMaker and tracks MQTT connectivity. Bluetooth LE is used during first-time Wi-Fi setup.

### State machine

```mermaid
stateDiagram-v2
    direction LR
    [*] --> WAITING
    WAITING --> BRIGHT : First stable LOW
    WAITING --> DARK : First stable HIGH
    BRIGHT --> DARK : Stable HIGH
    DARK --> BRIGHT : Stable LOW
```

*Figure 2. The Multisensor starts with an unknown light level. A stable GPIO34 reading selects the next state. This diagram describes the sensor, independently of plug power.*

The first reading comes from a startup notification. After that, the light task waits for an edge and then for 100 ms of quiet. It reports a change only when the sampled level differs from the previous one. A climate report can also include the last known light state.

<a id="freertos"></a>

## <img src="docs/assets/icons/rtos.svg" width="26" height="26" alt=""> FreeRTOS architecture

```mermaid
flowchart LR
    I["GPIO34 interrupt"] -->|Notify| L["ldr_task"]
    B["Startup"] -->|Notify once| L
    D["DHT11"] -->|Read| S["sensor_task"]
    L -->|Light| O["oledMutex<br/>Display buffer and I²C"]
    S -->|Climate| O
    L -->|Light| C["cloudMutex<br/>Cache and parameters"]
    S -->|Climate| C
    classDef task fill:#191919,stroke:#aaa,color:#fafafa
    class I,L,B,D,S,O,C task
    linkStyle default stroke:#888
```

*Figure 3. A direct notification wakes the light task. Both tasks share the OLED and cloud data, with a separate mutex for each resource.*

### Task design

| Multisensor task | Responsibility | Trigger and blocked condition | Priority | Stack |
| --- | --- | --- | ---: | ---: |
| `ldr_task` | Read GPIO34, cache light, refresh OLED | Blocks on a notification. Each new edge restarts the 100 ms wait. | 5 | 4,096 bytes |
| `sensor_task` | Read and validate climate, refresh OLED, request reports | Calls `vTaskDelay` for 3 s after each iteration. | 5 | 4,096 bytes |

Both tasks spend most of their time waiting. Equal priority lets either run when ready, and the light task can wake during the climate delay. Processing time adds to the three-second delay. While connected, the climate task spaces report attempts at least six seconds apart.

The plug uses RainMaker callbacks for power writes. Its application creates no separate relay polling task.

### Inter-task communication

| Mechanism | What it protects or signals |
| --- | --- |
| Direct notification | `ldrISR` calls `vTaskNotifyGiveFromISR`. The task reads the final pin level, so a burst of edges needs no queue of individual readings. |
| `oledMutex` | Prevents one task from clearing the OLED buffer while the other is drawing or transferring a frame. |
| `cloudMutex` | Keeps a light update from changing the cached value midway through a climate report. Each task releases this lock before taking the OLED lock. |
| Atomic connection flag | [AppNode](components/ch9_common/include/AppNode.hpp) shares MQTT connect and disconnect events with the reporting code. |

<a id="hardware"></a>

## <img src="docs/assets/icons/hardware.svg" width="26" height="26" alt=""> Hardware and circuit

> [!CAUTION]
> Disconnect power before wiring. Use a low-voltage demonstration load only. Keep mains voltage off the breadboard and relay setup. Check the [hardware guide](docs/hardware_setup.md) against your specific module before applying power.

### Components

| Quantity | Component | Purpose |
| ---: | --- | --- |
| 2 | ESP32 DevKit V1, ESP32-WROOM-32, 4 MB flash | One board per firmware project |
| 1 | DHT11 module | Temperature and relative humidity |
| 1 | LDR module with adjustable digital threshold | Bright or dark detection |
| 1 | SSD1306 128 × 64 I²C OLED | Local readout at `0x3C` |
| 2 | 5.1 kΩ resistors | External SDA and SCL pull-ups to 3.3 V |
| 1 | HL-52S V1.0 two-channel 5 V relay board | Channel 1 controls the demonstration load |
| As needed | USB data cables, jumpers, breadboard and low-voltage load | Programming and bench checks |

![Multisensor and Smart Plug control connections, detailed in the pin table below](docs/assets/connections.svg)

*Figure 4. Each ESP32 connects to its own peripherals. The diagram shows the control side of the documented HL-52S setup. Match the labels to the pins on your board.*

### Pin configuration

| Board | ESP32 pin | Module connection | Behavior |
| --- | --- | --- | --- |
| Multisensor | GPIO17 | DHT11 DATA | Check the module’s data pull-up. |
| Multisensor | GPIO34 | LDR DO | LOW = `BRIGHT`, HIGH = `DARK`. Use a driven 3.3 V signal. |
| Multisensor | GPIO21 / GPIO22 | OLED SDA / SCL | I²C port 0, address `0x3C`. |
| Smart Plug | GPIO26 | Relay IN1 | LOW = ON, HIGH = OFF. Firmware sets HIGH before enabling output. |

GPIO34 is [input-only and has no internal pull resistors](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/gpio.html#gpio-summary). Supply the three sensor-board modules from 3V3 and GND. The [relay wiring record](docs/hardware_setup.md) covers the separate logic and coil supplies, jumper position and unused input.

<a id="setup"></a>

## <img src="docs/assets/icons/setup.svg" width="26" height="26" alt=""> Getting started

### 1. Open the GitHub repository

Install PlatformIO Core or the PlatformIO extension for VS Code. For the physical demo, have the ESP RainMaker mobile app, Bluetooth and a 2.4 GHz Wi-Fi network with internet access ready.

```powershell
git clone https://github.com/REGINE-BERMUDO/HomeSync-ESP32-Smart-Home-Automation.git
cd HomeSync-ESP32-Smart-Home-Automation
pio --version
```

Keep both `firmware` projects and `components/ch9_common` together. Run the commands below from the repository root in a PlatformIO terminal.

### 2. Build both projects

Each project targets `esp32dev` with `espressif32@8.0.0`, ESP-IDF 6.1.0 and RainMaker 1.16.0. Keep the dependency locks for the [Multisensor](firmware/multisensor/dependencies.lock) and [Smart Plug](firmware/smart_plug/dependencies.lock).

```powershell
pio run -d firmware/smart_plug
pio run -d firmware/multisensor
```

When you open the repository root in VS Code, these builds also configure
IntelliSense. With PlatformIO installed through VS Code, you can run
**Tasks: Run Task** and select **Build both ESP32 applications and refresh IntelliSense**.
The workspace reads each ESP-IDF compilation database from
`.pio/build/esp32dev/` so the C/C++ extension can find the full compiler
paths. Rebuild after cleaning the build folders or moving the repository.

### 3. Upload over USB

Connect one board at a time. Identify its serial port, then replace `COM5` below with that port. This example flashes the Smart Plug.

```powershell
pio device list
pio run -d firmware/smart_plug -t upload --upload-port COM5
pio device monitor --port COM5 --baud 115200
```

Complete provisioning for this board. Close the monitor with **Ctrl+C**, connect the second board and repeat with `firmware/multisensor` and its port. Use the matching application on each board.

<a id="provisioning"></a>

### 4. Provision the boards

1. In the RainMaker app, add a device and scan the QR code printed in the serial monitor on first boot.
2. Complete Bluetooth LE provisioning for the 2.4 GHz network. Add both boards to the same account. A previously provisioned board can reconnect using saved credentials.
3. Look for `MQTT connected` on **both** serial monitors. Confirm that **Plug** exposes **Power** and **Multisensor** exposes **Temperature**, **Humidity** and **Light Status**.

Keep provisioning codes, Wi-Fi credentials and node identifiers out of shared logs and screenshots. See the [firmware setup guide](docs/firmware_setup.md) for additional build and upload notes.

### 5. Configure RainMaker

The firmware registers services and parameters. Create these rules and scenes in RainMaker to reproduce the recorded setup.

| Type | Name | Trigger | Action |
| --- | --- | --- | --- |
| Automation | Dark Detection | Multisensor → Light Status = `DARK` | Plug → Power ON |
| Automation | Light Detection | Multisensor → Light Status = `BRIGHT` | Plug → Power OFF |
| Scene | Welcome Home | Activate the scene | Plug → Power ON |
| Scene | Goodnight | Activate the scene | Plug → Power OFF |

Enable both light rules. To test scheduling separately, set two one-time actions a few minutes apart in `Asia/Manila` and hold the lighting steady.

<a id="alexa"></a>

## Amazon Alexa integration

### Alexa voice demonstration video

**[Watch or download the Alexa voice demonstration](docs/videos/alexa-voice-demo-2026-12-14.mp4)** · MP4 · approximately 38 seconds.

The recording shows the Alexa app beside the two ESP32 boards, OLED and
relay module. The app displays plug commands and a temperature response
while the hardware remains in view.

| Video timestamp | Demonstration |
| --- | --- |
| 00:08–00:12 | “Turn on the plug” appears in Alexa; the app replies “Got it” and the relay indicator lights up. |
| 00:20–00:24 | “Read the temperature for multi-sensor” appears; Alexa displays 23.4 °C while the OLED shows 23.6 °C. |
| 00:32–00:36 | “Turn off the plug” appears; the relay indicator is off by the close-up at 00:36. |

See the [Alexa video evidence notes](docs/alexa_voice_control.md#video-evidence)
for the recorded scope. The temperature values are separate cloud and
OLED observations; the clip does not establish synchronized samples.

We retained RainMaker as the connection between Alexa and
the two ESP32 boards. The RainMaker skill handles plug control and standard
temperature discovery. We also implemented a private custom skill,
**Lab Climate**, to answer temperature and humidity questions together.

### Connect the existing RainMaker skill

1. Confirm both boards are online in the RainMaker app and that the plug's
   manual Power control works.
2. In RainMaker, open **Settings → Voice Services → Amazon Alexa**.
3. Complete account linking with the RainMaker account that owns the nodes
   and the intended Amazon account. Alternatively, enable the **ESP RainMaker**
   skill from Alexa's **Skills & Games** and link that account.
4. Allow Alexa to discover devices, then check **Plug** and **Multisensor**
   under **Devices**.
5. Use each discovered device's name when speaking. If renamed, substitute
   the new name in the commands below.

The plug already exposes the standard `esp.device.plug` type and primary
`Power` parameter. Alexa commands use the same firmware callback as the
RainMaker app. The multisensor now declares
`esp.device.temperature-sensor` and assigns Temperature as its primary
parameter while preserving Humidity and Light Status.

| Intended command | Integration | Verification |
| --- | --- | --- |
| “Alexa, turn on Plug.” | Existing ESP RainMaker skill | App command, acknowledgement and relay indicator ON recorded in the video above |
| “Alexa, turn off Plug.” | Existing ESP RainMaker skill | App command and relay indicator OFF recorded in the video above |
| “Alexa, what is the temperature of Multisensor?” | Standard temperature-sensor discovery through RainMaker | Temperature response recorded for “Read the temperature for multi-sensor”; exact wording here not demonstrated |
| “Alexa, ask lab climate for the humidity.” | Private Lab Climate custom skill | Handler tested locally; deployment pending |
| “Alexa, ask lab climate for temperature and humidity.” | Private Lab Climate custom skill | Handler tested locally; deployment pending |

Follow the [account-linking guide](docs/alexa_voice_control.md) for plug
control. The Lab Climate commands need the separate deployment described
below. RainMaker account linking by itself does not deploy this custom skill.

### What we implemented for climate queries

The [multisensor firmware](firmware/multisensor/src/main.cpp) publishes the
DHT11's Celsius temperature and relative humidity to RainMaker. We added
a read-only **Reading Time** field with the sample's Unix timestamp.
The custom skill uses that field to reject readings older than 60 seconds,
invalid values and unsynchronized timestamps.

```mermaid
flowchart LR
    U["Voice question"] --> A["Alexa<br/>Lab Climate"]
    A --> F["AWS Lambda handler"]
    S["AWS Secrets Manager<br/>RainMaker credential"] --> F
    F -->|Read latest parameters| C["ESP RainMaker"]
    M["Multisensor<br/>DHT11"] -->|Wi-Fi / MQTT| C
    F -->|Speech and display card| A
```

The handler speaks **degrees Celsius** and **percent relative humidity**.
Every successful reading request also returns a card containing both values,
including when the spoken question asks for only temperature or humidity.
For example, a card could show the following sample values.

```text
Lab Climate - DHT11
Temperature: 23.4 °C
Relative humidity: 54.0 %
```

The card appears in Alexa's Activity view and may display on compatible
Alexa screens. It is separate from the RainMaker Multisensor device tile.
Alexa's app or device temperature-unit preference controls that tile's
Celsius/Fahrenheit display. Firmware already reports Celsius. Displaying
humidity on the native tile depends on the RainMaker Alexa integration
and has not been verified here.

### Where the Alexa files belong

| File or directory | Purpose |
| --- | --- |
| [docs/alexa_voice_control.md](docs/alexa_voice_control.md) | RainMaker account linking, plug commands and serial checks |
| [integrations/alexa_climate/README.md](integrations/alexa_climate/README.md) | Full custom-skill setup and deployment instructions |
| [model.json](integrations/alexa_climate/model.json) | Import into the Alexa Developer Console interaction model; defines the lab climate invocation and reading intents |
| [src/skill.py](integrations/alexa_climate/src/skill.py) | Deploy as the Lambda handler; reads RainMaker and builds speech and card responses |
| [template.yaml](integrations/alexa_climate/template.yaml) | AWS SAM template for Lambda, execution permissions and the Alexa trigger |
| [configure_secret.py](integrations/alexa_climate/configure_secret.py) | Run locally to place the RainMaker refresh credential and node ID in AWS Secrets Manager |
| [test_skill.py](integrations/alexa_climate/test_skill.py) | Local handler tests with simulated cloud responses |

The custom skill serves one configured Alexa household and one RainMaker
node. It needs an Amazon Developer account, an AWS account and access to
the RainMaker node. Its credential belongs in Secrets Manager. It should
not be placed in the ESP32 firmware, interaction model or repository.
AWS Lambda and Secrets Manager usage can incur charges.

To activate it, upload the timestamp-enabled multisensor firmware, create
a Custom skill in the Alexa Developer Console, import the interaction model,
configure the AWS secret, deploy the SAM template and connect the returned
Lambda ARN to the skill. The [deployment guide](integrations/alexa_climate/README.md)
includes the account restrictions, commands and development-test procedure.

### Alexa verification status

The multisensor firmware built successfully after the metadata and timestamp
changes. **All 13 custom-skill tests passed locally**, covering reading
responses, Celsius and humidity cards, stale data, cloud failures and
account restrictions. The AWS deployment template passed local validation.
These checks used simulated cloud responses.

The video above documents live Alexa app plug commands and a temperature
response. It does not establish deployment of the separate Lab Climate
Lambda skill or humidity queries. Those cloud deployment checks remain
unverified. These results are separate from the
[nine on-board Unity cases](docs/unit_testing.md), which test climate
validation and relay-level mapping.

<a id="demo"></a>

## <img src="docs/assets/icons/records.svg" width="26" height="26" alt=""> Demonstration

### ESP RainMaker automation demonstration video

**[Watch or download the ESP RainMaker demonstration](docs/videos/rainmaker-automation-demo-2026-12-14.mp4)** · MP4 · approximately 22 seconds.

The recording shows the RainMaker app, both ESP32 boards, the OLED and
relay module together. Covering and uncovering the light sensor triggers
the Dark Detection and Light Detection automations.

| Video timestamp | Demonstration |
| --- | --- |
| 00:00 | RainMaker lists Plug and Multisensor beside the powered hardware. |
| Around 00:05 | With the sensor covered, the OLED shows DARK; RainMaker reports Dark Detection successfully executed, the Plug tile is ON and the relay indicator is lit. |
| Around 00:07 | With the sensor uncovered, the OLED shows BRIGHT; RainMaker reports Light Detection successfully executed, the Plug tile is OFF and the relay indicator is off. |
| 00:17–00:20 | OLED close-ups show DARK changing to BRIGHT while temperature and humidity remain displayed. |

See the [automation video evidence notes](docs/automation_tests.md#video-evidence)
for the recording's context. The relay indicator shows the commanded
state; contact movement or a connected load is not visible.

### From daylight to darkness and back

1. Shine light on the LDR. Adjust its threshold until the OLED shows `BRIGHT`. Set the plug to OFF.
2. Cover the LDR. Check for `DARK` on the OLED and in the app, then look for `Plug: ON` on the plug’s serial monitor.
3. Uncover it. Check for `BRIGHT` and `Plug: OFF`. Watch the low-voltage load separately to confirm physical switching.
4. Check that temperature and humidity continue to update. For a manual test, keep the light steady and activate **Welcome Home**, then **Goodnight**.

The [December 11 automation record](docs/automation_tests.md) includes these excerpts from two separate serial monitors during the return to bright light.

```text
I (18760) multisensor: Light status: BRIGHT
I (18760) esp_rmaker_param: Reporting params: {"Multisensor":{"Light Status":"BRIGHT"}}
```

```text
I (29346) esp_rmaker_param: Received params: {"Plug":{"Power":false}}
I (29356) smart_plug: Plug: OFF
I (29356) esp_rmaker_param: Reporting params: {"Plug":{"Power":false}}
```

*Figure 5. The sensor reports bright light and the plug receives an OFF command. The two boards have independent clocks, so these timestamps cannot establish end-to-end latency.*

### Wokwi simulation and hardware evidence

This project runs on two physical ESP32 boards. The repository has no Wokwi circuit or simulation configuration. The [connection diagram](docs/assets/connections.svg) and the recorded serial output document the setup and behavior. A bench photo and a finished-system screenshot are still missing.

<a id="verification"></a>

## <img src="docs/assets/icons/verification.svg" width="26" height="26" alt=""> Testing and verification

### Unit testing and static analysis video

[Watch or download the verification recording](docs/videos/unit-testing-static-analysis-2026-12-14.mp4) · MP4 · approximately 1 minute 14 seconds.

| Jump to | Evidence shown |
| --- | --- |
| 00:07–00:14 | Cppcheck PASSED for both projects: 0 high, 0 medium and 6 low findings per project. |
| 00:21–00:43 | Smart Plug Unity suite: 2 of 2 cases passed. |
| 00:50–01:04 | Multisensor Unity suite: 7 of 7 cases passed. |

The recording shows terminal results being reviewed. See the
[unit testing notes](docs/unit_testing.md#video-evidence) and
[static analysis notes](docs/static_analysis_results.md#video-evidence)
for the timestamps, source context and verification scope.

**OTA update verification: PASSED (user-confirmed).** Both nodes received
firmware wirelessly through RainMaker, rebooted and reported the new
firmware version. This confirmation is separate from the video's serial
upload. See the [OTA status](#ota).

### Application builds

Both applications compiled and linked on December 13, 2026, from [`920f0ea`](https://github.com/REGINE-BERMUDO/HomeSync-ESP32-Smart-Home-Automation/commit/920f0eaa439acaca2a05e53093fe05a9571d6bc9). Each binary fits within one 1,900,544-byte OTA slot. These results replace the pending build status in the earlier setup and testing notes.

| Project | Version | RAM used | `firmware.bin` | Slot space left | Build |
| --- | --- | ---: | ---: | ---: | --- |
| `smart_plug` | 1.0.0 | 60,996 B | 1,727,504 B | 173,040 B | Passed |
| `multisensor` | 1.0.0 | 61,200 B | 1,726,944 B | 173,600 B | Passed |

PlatformIO reported RAM usage at build time. The remaining slot space uses the actual binary length. Esptool verified both project names, versions, checksums and validation hashes. Both generated configurations enable bootloader rollback and the certificate bundle. No image was flashed during these checks.

### Unit testing

The Unity suites are preserved on `test/static-analysis-and-unit-testing`. All **9 cases passed on ESP32 hardware**, with 7 Multisensor cases on COM23 and 2 Smart Plug cases on COM4. See the [serial evidence and test scope](docs/unit_testing.md).

| Suite | Cases | Expected behavior |
| --- | ---: | --- |
| [Multisensor](https://github.com/REGINE-BERMUDO/HomeSync-ESP32-Smart-Home-Automation/blob/5f950778ad7f0b8e0403bd6935da1fffd255d204/firmware/multisensor/test/test_climate/test_main.cpp) | 7 | [`validClimate`](https://github.com/REGINE-BERMUDO/HomeSync-ESP32-Smart-Home-Automation/blob/5f950778ad7f0b8e0403bd6935da1fffd255d204/firmware/multisensor/include/Climate.hpp) accepts 0–50 °C and 20–90% RH inclusive. The cases cover a typical reading, both limits and four out-of-range inputs. |
| [Smart Plug](https://github.com/REGINE-BERMUDO/HomeSync-ESP32-Smart-Home-Automation/blob/5f950778ad7f0b8e0403bd6935da1fffd255d204/firmware/smart_plug/test/test_relay/test_main.cpp) | 2 | [`relayLevel`](https://github.com/REGINE-BERMUDO/HomeSync-ESP32-Smart-Home-Automation/blob/5f950778ad7f0b8e0403bd6935da1fffd255d204/firmware/smart_plug/include/Relay.hpp) returns 0 for ON and 1 for OFF. |

<details>
<summary><strong>Rebuild the test suites or run them on hardware</strong></summary>

These commands build both test binaries without a board.

```powershell
pio test -d firmware/multisensor --without-uploading --without-testing
pio test -d firmware/smart_plug --without-uploading --without-testing
```

For hardware execution, disconnect the load and connect only the intended test board. Run the command for that board. Uploading a test binary replaces its application. Restore the corresponding application over USB afterward.

```powershell
pio test -d firmware/multisensor
pio test -d firmware/smart_plug
```

The [unit test record](https://github.com/REGINE-BERMUDO/HomeSync-ESP32-Smart-Home-Automation/blob/5f950778ad7f0b8e0403bd6935da1fffd255d204/docs/unit_testing.md) lists every input and expected result, along with the separate compile-time checks.

</details>

### Static code analysis

The latest [user-supplied Cppcheck runs](docs/static_analysis_results.md) both passed with **0 high, 0 medium and 6 low findings per project**. The historical scan below used different options and reported one low finding per project.

Both Cppcheck 2.11 scans on `920f0ea` passed. Each scan covered its application’s `main.cpp` and the shared `AppDriver.cpp` and `AppNode.cpp`. Both reported the same low-severity suggestion.

| Finding | Location | Interpretation |
| --- | --- | --- |
| `constVariablePointer` · Low | [AppNode.cpp, line 74](components/ch9_common/src/AppNode.cpp#L74) | The function checks `name_param` for null and passes it to a RainMaker API that accepts a pointer to const. Declaring the pointed-to value const would express that intent. The suggestion remains open. |

The [earlier scan](https://github.com/REGINE-BERMUDO/HomeSync-ESP32-Smart-Home-Automation/blob/5f950778ad7f0b8e0403bd6935da1fffd255d204/docs/static_analysis.md) recorded zero findings at `f157069`. Its notes also explain why both projects exclude package headers with `check_skip_packages = yes`. Cppcheck could not parse the Xtensa GCC header `bits/c++config.h`. Excluding it limits visibility into package definitions.

```powershell
pio check -d firmware/multisensor -v
pio check -d firmware/smart_plug -v
```

Confirm each log lists all three source files. The `unix32` model approximates 32-bit data sizes. It cannot verify interrupt timing, cloud delivery or relay operation.

### Functional verification

The following results come from **December 11, 2026**, before the OTA changes. The links lead to the original procedures and logs.

| Test | Expected | Recorded observation | Result |
| --- | --- | --- | --- |
| [One-time schedules](docs/scheduling_tests.md) | ON at 14:31, OFF at 14:36 in Manila | The plug reported ON, then OFF at the scheduled times. | Passed |
| [Welcome Home and Goodnight](docs/scenes_tests.md) | Turn on, then off | The app and plug logs showed ON, then OFF. | Passed |
| [Dark Detection](docs/automation_tests.md) | Cover sensor → ON | The plug received `Power: true` and reported ON. | Passed |
| [Light Detection](docs/automation_tests.md) | Uncover sensor → OFF | The sensor reported `BRIGHT` and the plug reported OFF. | Passed |
| [Combined automation](docs/automation_tests.md) | Both rules work together | Both transitions occurred while climate reporting continued. | Passed |

<a id="ota"></a>

### OTA and current hardware checks

**Status: PASSED (user-confirmed).** The user confirmed successful RainMaker
wireless firmware delivery, reboot and reporting of the new firmware version
on both nodes. Exact tested versions and OTA job logs were not supplied.
Rollback/recovery verification remains a separate outstanding check.

Both the [Smart Plug](firmware/smart_plug/partitions.csv) and [Multisensor](firmware/multisensor/partitions.csv) partition tables reserve two `0x1D0000` application slots. Check the project name and version of `firmware/<project>/.pio/build/esp32dev/firmware.bin` before deploying an update.

Remaining hardware checks cover startup with the relay off, reconnect behavior, rollback and a repeat of the functional tests after OTA. Follow the [OTA guide](docs/ota_guide.md) and [system checklist](docs/system_testing.md).

## <img src="docs/assets/icons/engineering.svg" width="26" height="26" alt=""> Engineering decisions and lessons learned

| Challenge | Design choice | Trade-off |
| --- | --- | --- |
| A light signal can flicker near its threshold. | Wait for 100 ms without another edge before sampling GPIO34. | Short pulses disappear. A noisy signal can delay a decision. |
| A light change can occur while MQTT is offline. | Cache the level and include it in the next valid connected climate report. | Repeated DHT11 failures can delay synchronization. |
| The relay uses inverted logic. | Set GPIO26 HIGH at startup and drive it LOW for ON commands. | A correct GPIO value alone cannot establish that the contacts moved. |
| A successful report request can still leave the app stale. | Log that the firmware requested a report and compare both devices’ logs with the app. | Verifying one automation requires observations at multiple points. |

### Limitations

- The LDR provides a threshold state. It cannot measure lux. A failed DHT11 read can leave the last valid climate values on screen.
- Cross-device automation depends on cloud connectivity. A later schedule, scene or manual command can change the output again.
- The reported power value tracks the commanded GPIO state. There is no current sensor or relay-contact feedback.

### Future improvements

1. Track the age of the last valid climate reading and show a stale-data indicator on the OLED.
2. Resend cached light status on MQTT reconnection even if the DHT11 is unavailable.
3. Repeat the nine Unity cases after relevant logic changes. Record physical load behavior during power cycles, network outages and OTA recovery separately.

<a id="records"></a>

## <img src="docs/assets/icons/records.svg" width="26" height="26" alt=""> GitHub repository and project records

### Repository structure

```text
HomeSync-ESP32-Smart-Home-Automation/
├── components/ch9_common/       Shared AppDriver and AppNode classes
│   ├── include/
│   └── src/
├── firmware/
│   ├── multisensor/             DHT11, LDR, OLED and RainMaker reports
│   │   └── src/main.cpp
│   └── smart_plug/              Relay, schedules and scenes
│       └── src/main.cpp
├── integrations/alexa_climate/  Private Alexa climate skill and deployment guide
├── docs/                        Setup guides, test records and artwork
└── README.md
```

[Source on GitHub](https://github.com/REGINE-BERMUDO/HomeSync-ESP32-Smart-Home-Automation) · [Development history](https://github.com/REGINE-BERMUDO/HomeSync-ESP32-Smart-Home-Automation/commits/main/) · [Architecture notes](docs/system_architecture.md) · [Original project status](docs/project_completion.md)

## <img src="docs/assets/icons/troubleshooting.svg" width="26" height="26" alt=""> Troubleshooting

<details>
<summary><strong>The OLED changes but the plug stays off</strong></summary>

Check `MQTT connected` on both nodes. Compare the OLED with **Multisensor → Light Status** in RainMaker. If the app has the correct value, check the enabled rule, its spelling and the target **Plug → Power**. Look for a received write on the plug. A report request on the sensor alone cannot confirm delivery.

</details>

<details>
<summary><strong>The light state is reversed or unstable</strong></summary>

Check the LDR module’s digital output on GPIO34. The firmware interprets LOW as bright and HIGH as dark. Adjust the module threshold until covered and uncovered readings are stable.

</details>

<details>
<summary><strong>The OLED is blank or the numbers stop changing</strong></summary>

Check I²C address `0x3C`, SDA on GPIO21 and SCL on GPIO22. If the light line updates while the climate values stay fixed, look for DHT11 read or range warnings on the serial monitor.

</details>

See [troubleshooting](docs/troubleshooting.md) for provisioning, scheduling, firmware size and OTA recovery checks.

<a id="references"></a>

## <img src="docs/assets/icons/references.svg" width="26" height="26" alt=""> References and acknowledgments

- **Alexa integration** — [ESP RainMaker voice assistant guide](https://docs.rainmaker.espressif.com/docs/dev/firmware/fw_usage_guides/voice-assistant-usage/), [hosting an Alexa custom skill in Lambda](https://developer.amazon.com/en-US/docs/alexa/custom-skills/host-a-custom-skill-as-an-aws-lambda-function.html) and [Alexa display cards](https://developer.amazon.com/en-US/docs/alexa/custom-skills/include-a-card-in-your-skills-response.html).

- **Firmware foundation** — Vedat Ozan Öner, [*Developing IoT Projects with ESP32*, second edition, Chapter 9](https://github.com/PacktPublishing/Developing-IoT-Projects-with-ESP32-2nd-edition/tree/main/ch9). This project adapts the shared node design for the two DevKit V1 boards.
- **Platform documentation** — [ESP RainMaker](https://docs.rainmaker.espressif.com/), [ESP-IDF FreeRTOS](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/freertos_idf.html) and [ESP32 GPIO](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/gpio.html).

---

<div align="center">

**HomeSync: ESP32 Smart Home Automation** · BCA152 · ESP RainMaker

[Back to top](#homesync-esp32-smart-home-automation)

</div>
