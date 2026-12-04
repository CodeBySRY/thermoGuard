# Project Charter — ThermoGuard

## 1. Project Summary
**ThermoGuard** is a partitioned embedded temperature-monitoring and alarm system consisting of:
1. A **PIC18F4550 Real-Time Sensor Node** (5 V domain) responsible for deterministic sensor acquisition, local display, user threshold controls, hysteresis-protected alarming, watchdog safety, and framed UART telemetry.
2. An **ESP32 Connectivity Gateway** (3.3 V domain) running FreeRTOS that validates incoming UART frames, maintains a mutex-protected telemetry state, detects node dropouts, and serves a live web dashboard over its own WiFi Access Point (`192.168.4.1`).

## 2. Engineering Objective & Course Alignment
All graded microcontroller fundamentals reside on the **PIC18F4550** taught in our Microcontroller Interfacing course: 2-channel 10-bit ADC with channel multiplexing, Timer0 interrupt scheduling, 4-bit 16x2 LCD interfacing, non-blocking debounced button inputs, alarm hysteresis, EUSART serial framing with checksums, and Watchdog Timer (WDT) recovery.

The **ESP32** serves strictly as a UART-attached connectivity peripheral, adding one focused advanced capability: dual-core FreeRTOS task separation (`uartTask` + `webTask`) with Mutex synchronization and live browser monitoring.

## 3. Scope Boundaries

### Core Deliverables (Must Complete)
* **PIC18 Node:** LM35 temperature + 10 kΩ potentiometer on `AN0`/`AN1`, 1.000 s Timer0 interrupt tick (zero blocking delays), 16x2 LCD, debounced UP/DOWN limit buttons (10–80 °C), alarm LED & buzzer with 1.0 °C hysteresis, 9600 8N1 UART TX (`$DATA,...*CS\r\n`), and Watchdog Timer (~2 s timeout).
* **ESP32 Gateway:** SoftAP-only WiFi (`ThermoGuard-AP` at `192.168.4.1`), two FreeRTOS tasks (`uartTask` on Core 1, `webTask` on Core 0) sharing state via one Mutex, XOR checksum validation, `GET /` dashboard, `GET /data` JSON API, and `NODE OFFLINE` detection after 3.5 s of silence.

### Stretch Goals (Only After Core Hardware Works on Fri 11 Dec)
* **S1:** Two-way remote alarm limit setting from the web dashboard (`$SET` / `$ACK` + FreeRTOS command queue).
* **S2:** Live browser-side JavaScript trend chart (last 60 samples stored in browser memory).
* **S3:** Persist the user-configured alarm limit in PIC18 internal Data EEPROM.

### Explicitly Out of Scope (Cut)
* FPGA integration, DS1307 RTC, BME280/I2C sensor (due to counterfeit BMP280 risk), WiFi Station mode / router reconnection, ESP32-side history ring buffer, MQTT, and OTA updates.

## 4. Schedule & Milestone Gates

| Date | Milestone / Gate | Required Output |
| :--- | :--- | :--- |
| **Fri 4 Dec (00:30)** | Tooling Gate | MPLAB X build, Proteus blink, Wokwi boot, Git repo live. |
| **Sat 5 Dec (21:00)** | PIC Core Gate | LCD reading, buttons, and hysteresis alarm working in Proteus. |
| **Sun 6 Dec (18:00)** | M1 Feature Freeze | All Proteus & Wokwi evidence captured; docs finalized; tag `v0.1-m1`. |
| **Mon 7 Dec** | **Milestone 1** | Complete circuit design, dual simulations, schematic PDF, BOM, acquired parts. |
| **Fri 11 Dec** | Hardware Bring-Up | PIC standalone -> PIC-to-PC (USB-TTL) -> PIC-to-ESP32 through level shifter. |
| **Sat 12 Dec** | Integration & Load Test | Full hardware verification, S1 go/no-go decision, 20-request `load_test.py`. |
| **Sun 13 Dec** | Final Freeze & Viva Prep | Clean labelled breadboard, printed report, individual mock viva; tag `v1.0-demo`. |
| **Mon 14 Dec** | **Milestone 2** | Final hardware demo and individual viva. |

## 5. Industry Framing
Partitioning deterministic real-time sensing/alarming onto a dedicated host microcontroller while offloading WiFi/TCP-IP networking to a separate UART-connected wireless module is a standard industrial IoT architecture. A well-documented example of this host-MCU plus ESP32-over-UART pattern is **Espressif's ESP-AT firmware**, where a host MCU communicates with an ESP32 over a framed serial link without running a networking stack on the real-time controller.