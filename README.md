# ThermoGuard: PIC18 Real-Time Sensor Node + ESP32 WiFi Gateway

**ThermoGuard** is a temperature-monitoring and alarm node built on a **PIC18F4550** microcontroller, paired with an **ESP32** WiFi gateway running FreeRTOS. The PIC18 handles all real-time sensing, local display, button control, alarm hysteresis, and watchdog protection, while the ESP32 acts as a UART-attached connectivity peripheral serving a live web dashboard.

## Team & Module Ownership

| Role | Name | Reg. No. | Primary Ownership |
| :--- | :--- | :--- | :--- |
| **Member A** | Aizaz Rafique | 2024079 | PIC18 firmware (`firmware/pic18_node/`), MPLAB X builds |
| **Member B** | Shayan Rizwan | 2024585 | ESP32 FreeRTOS gateway (`firmware/esp32_gateway/`), Wokwi sim |
| **Member C** | [Muhammad Abdullah] | 2024318 | Proteus simulation, hardware/wiring, repo & docs |

*(Note: Viva evaluation is individual. Every member reviews pull requests from other modules and must be able to explain every file in this repository.)*

## System Architecture

```text
LM35  ---> \
POT   --->  [ PIC18F4550 ] ---> 16x2 LCD / Red LED / Buzzer / Green Heartbeat LED
BTNS  ---> /      |
                  | UART TX (9600 8N1, $DATA,<temp>,<aux>,<lim>,<alm>*<CS>\r\n)
                  v
         [5V <-> 3.3V Level Shifter]
                  |
                  v
           [ ESP32 Gateway ]  (FreeRTOS: uartTask + webTask + dataMutex)
                  |
                  v
           WiFi SoftAP ("ThermoGuard-AP" -> [http://192.168.4.1](http://192.168.4.1))
                  |
                  v
           Web Browser (Live Telemetry + Alarm + NODE OFFLINE Badge)
```

## Repository Structure

```text
thermoguard/
├── README.md
├── .gitignore
├── docs/
│   ├── 00_charter.md          # Project scope, milestones, industry framing
│   ├── 01_requirements.md     # REQ-01 to REQ-10 & stretch goals
│   ├── 02_interface_spec.md   # UART frame format, XOR checksum, HTTP/JSON API
│   ├── 03_test_plan.md        # Verification procedures & pass/fail matrix
│   ├── 04_decision_log.md     # Engineering trade-offs & defect resolutions
│   └── evidence/              # Proteus, Wokwi, MPLAB stopwatch & hardware proofs
├── hardware/
│   ├── schematic.pdf
│   ├── bom.csv
│   └── pinmap.md
├── firmware/
│   ├── pic18_node/            # MPLAB X (.X) XC8 project
│   └── esp32_gateway/         # Arduino-ESP32 FreeRTOS sketch
├── sim/
│   ├── proteus/               # Proteus 8 PIC18 simulation project
│   └── wokwi/                 # Wokwi ESP32 simulation config & logs
└── tools/
    ├── checksum_test.c        # Standalone XOR verification helper
    └── load_test.py           # 20-request HTTP stability test (Week 2)
```

## Milestones

* **Milestone 1 (Mon 7 Dec 2026) — Tag `v0.1-m1`:** Complete PIC18 firmware + Proteus simulation evidence, ESP32 FreeRTOS code + Wokwi evidence, schematic PDF, BOM, acquired parts, and core documentation.
* **Milestone 2 (Mon 14 Dec 2026) — Tag `v1.0-demo`:** Integrated breadboard hardware (PIC18 + level shifter + ESP32), verified live dashboard, 20-request load test, final report, and individual viva.
