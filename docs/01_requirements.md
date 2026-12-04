# System Requirements Specification — ThermoGuard

## 1. Core Functional & Performance Requirements

| ID | Requirement | Target Subsystem | Verification Method |
| :--- | :--- | :--- | :--- |
| **REQ-01** | Sample analog sensors every **1.000 s** using Timer0 hardware interrupts (10 ms base tick, zero blocking delays). | PIC18 | MPLAB X Simulator stopwatch & Proteus Logic Analyzer on `RC0`. |
| **REQ-02** | Display live temperature and alarm limit on the 16x2 LCD within **±0.5 °C** accuracy (plus auxiliary ADC reading). | PIC18 | Sweep LM35 from 20 °C to 45 °C in Proteus and compare LCD vs. LM35. |
| **REQ-03** | Activate alarm (Red LED + Buzzer) when `Temp >= Limit`, and clear alarm only when `Temp <= Limit - 1.0 °C` (1.0 °C hysteresis). | PIC18 | Proteus upward and downward LM35 sweep across the threshold. |
| **REQ-04** | Adjust alarm limit between **10 °C and 80 °C** using debounced physical UP (`RB0`) and DOWN (`RB1`) push buttons. | PIC18 | Button press and bounds test in Proteus and hardware. |
| **REQ-05** | Transmit framed ASCII telemetry `$DATA,<temp>,<aux>,<lim>,<alm>*<CS>\r\n` once per second at **9600 bps, 8N1**. | PIC18 | Proteus Virtual Terminal & Logic Analyzer ($104.2\ \mu\text{s}$ bit time). |
| **REQ-06** | Verify the XOR checksum on every received frame; silently reject corrupted frames and increment `bad_cs`. | ESP32 | Inject corrupted checksum frames in Wokwi and hardware. |
| **REQ-07** | Enable PIC18 Watchdog Timer (`WDT = ON`, ~2.0 s timeout) serviced only in `main()` to reset a hung node automatically. | PIC18 | Trigger intentional hang (`while(1);`) test hook in Proteus and verify reboot. |
| **REQ-08** | Serve a live web dashboard (`GET /`) and JSON endpoint (`GET /data`) at `http://192.168.4.1` matching the PIC18 LCD within 1 s. | ESP32 | Real hardware integration test in Week 2. |
| **REQ-09** | Display `NODE OFFLINE` (`"online": false`) if no valid UART frame is received for **3.5 seconds**, and auto-recover when frames resume. | ESP32 | Pause frame injection in Wokwi; unplug/replug UART wire on hardware. |
| **REQ-10** | Handle **20 rapid HTTP requests** to `/data` without crashing, leaking heap memory, or starving FreeRTOS tasks. | ESP32 | Run `tools/load_test.py` and verify stable `free_heap` and stack high-water marks. |

## 2. Architectural & Hardware Constraints
* **C-01 (Voltage Safety):** PIC18 (5 V) and ESP32 (3.3 V) UART lines must pass through a bidirectional logic level shifter (`BSS138`) with a shared common ground (`GND`).
* **C-02 (Concurrency Safety):** ESP32 runs exactly two application FreeRTOS tasks (`uartTask` on Core 1, `webTask` on Core 0) sharing telemetry data through one FreeRTOS Mutex (`dataMutex`).
* **C-03 (No Blocking Delays):** Neither the PIC18 main loop nor ESP32 tasks may use long blocking delays that starve interrupts, the Watchdog Timer, or the FreeRTOS Idle task.
* **C-04 (Standalone WiFi):** ESP32 operates in **SoftAP-only** mode (`ThermoGuard-AP`) so demos never depend on lab WiFi or internet access.

## 3. Stretch Requirements (Post-Core Only)
* **S1:** Remote alarm limit update from dashboard (`POST /threshold` -> FreeRTOS queue -> `$SET,<lim>*<CS>` -> PIC18 -> `$ACK,<lim>*<CS>`).
* **S2:** Client-side JavaScript chart showing the last 60 temperature readings.
* **S3:** Store and restore the alarm limit using PIC18 internal Data EEPROM.