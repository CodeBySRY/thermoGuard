# Test & Verification Plan — ThermoGuard

Every test maps directly to `docs/01_requirements.md`. Save screenshots and logs into `docs/evidence/` using the filenames listed below.

## Verification Matrix

| Test ID | REQ | Environment | Exact Test Procedure | Expected Pass Criteria | Evidence File | Status |
| :--- | :---: | :--- | :--- | :--- | :--- | :---: |
| **T-01a** | REQ-01 | MPLAB X Sim | Set breakpoint on `flag_1s = true` in `main.c`; run Stopwatch between two hits. | Elapsed time = `1.000 s` (±1 ms). | `t01_mplab_stopwatch.png` | [ ] |
| **T-01b** | REQ-01 | Proteus | Probe `RC0` (heartbeat) and `RC6` (UART TX) on Logic Analyzer. | `RC0` toggles every `1.0 s`; UART bit width = `104 µs` (±2 µs). | `t01_logic_analyzer.png` | [ ] |
| **T-02** | REQ-02 | Proteus | Sweep `LM35` at `20`, `27`, `35`, `45 °C`; vary `POT-HG` (`AN1`) from 0% to 100%. | LCD matches LM35 within `±0.5 °C`; `A:` tracks `0`–`1023`. | `t02_lcd_sweep.png` | [ ] |
| **T-03** | REQ-03 | Proteus | With `Lim=30C`, sweep LM35 up to `30 °C`, then down to `29.5 °C`, then `29.0 °C`. | Alarm ON at `30.0 °C`; stays ON at `29.5 °C`; turns OFF at `29.0 °C`. | `t03_hysteresis.png` | [ ] |
| **T-04** | REQ-04 | Proteus | Click `UP` (`RB0`) 3 times and `DOWN` (`RB1`) 2 times; test clamping at `10` and `80`. | Limit changes cleanly by `1 °C` per press (no bounce); stays in `[10, 80]`. | `t04_buttons.png` | [ ] |
| **T-05** | REQ-05 | Proteus | Open Virtual Terminal (`9600 8N1`); observe output for 5 seconds. | One `$DATA,...*CS` frame per second; manual XOR matches `*CS`. | `t05_virtual_term.png` | [ ] |
| **T-06** | REQ-06 | Wokwi | Send `$DATA,27.5,512,30,0*0B`, then `$DATA,27.5,512,30,0*FF`. | Valid frame prints `[UART OK]`; bad frame prints `[UART ERR]` & `BadCS:1`. | `t06_wokwi_cs.png` | [ ] |
| **T-07** | REQ-07 | Proteus | Enable WDT test hook (`while(1);` when both buttons pressed); trigger hang. | Green heartbeat stops, then PIC resets and restarts cleanly in `~2.0 s`. | `t07_wdt_reset.png` | [ ] |
| **T-08** | REQ-08 | Hardware (W2) | Connect phone/laptop to `ThermoGuard-AP`, open `http://192.168.4.1`, warm LM35 & turn pot. | Browser values and alarm badge match physical LCD within `1 s`. | `t08_hw_dashboard.png` | [ ] |
| **T-09** | REQ-09 | Wokwi & HW | Stop sending frames in Wokwi (W1) / unplug UART wire on hardware (W2) for 5 s, then reconnect. | Status changes to `NODE OFFLINE` after `3.5 s` and auto-recovers on resume. | `t09_offline_test.png` | [ ] |
| **T-10** | REQ-10 | Hardware (W2) | Run `python tools/load_test.py` (20 rapid GET `/data` requests). | 20/20 `200 OK` valid JSON; zero crashes; `free_heap` returns to baseline; stack HWM > 512 B. | `t10_load_test.png` | [ ] |

## Standard Test Vectors (Pre-Verified XOR Checksums)
* **Valid Normal:** `$DATA,27.5,512,30,0*0B`
* **Corrupted Checksum:** `$DATA,27.5,512,30,0*FF` *(must be rejected)*
* **Garbage Prefix Resync:** `junk123$DATA,27.5,512,30,0*0B` *(must resync on `$` and accept)*
* **Stretch S1 Commands (Week 2):** `$SET,35*68` (ACK: `$ACK,35*63`), `$SET,25*69` (ACK: `$ACK,25*62`)