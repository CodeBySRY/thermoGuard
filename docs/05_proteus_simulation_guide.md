# ThermoGuard Proteus 8 Simulation Guide & Output Analysis

This document explains every hardware connection in `sim/proteus/thermoguard_pic18.pdsprj`, why each part is wired that way, what our simulation outputs prove, and how to run every test case live in front of our instructor.

---

## 1. Evidence Files Referenced in This Guide

All simulation screenshots are stored in `docs/evidence/`:

| File Path | What It Shows | Requirement Proven |
| :--- | :--- | :--- |
| `docs/evidence/t01_mplab_stopwatch.png` | MPLAB X Simulator stopwatch measuring `1.001174 s` between Timer0 1-second ticks | `REQ-01` |
| `docs/evidence/t02_t03_proteus_alarm_active.png` | Full Proteus schematic running with LM35 at `32.0 C`, LCD showing `T:32.2C A: 511` and `Lim:30C ALARM!`, Red LED ON, Green LED blinking | `REQ-02`, `REQ-03` |
| `docs/evidence/t05_virtual_term.png` | Proteus Virtual Terminal printing valid `$DATA,32.2,511,30,1*0A` frames once per second at 9600 8N1 | `REQ-05` |
| `docs/evidence/t01_logic_analyzer.png` | Logic Analyser waveform capture of `RC0` (1 s heartbeat) and `RC6` (UART TX bit width of `~104 us`) | `REQ-01`, `REQ-05` |

---

## 2. Step-by-Step Breakdown of Every Connection (What & Why)

Our simulation uses **one** microcontroller (`U1`, a **PIC18F4550**) running at `8 MHz`. Every block around `U1` plays one clear job.

### 2.1 Clock Circuit (`X1`, `C1`, `C2` on Pins 13 & 14)
* **Connections:** `X1` (`8 MHz` crystal) connects directly across `U1` Pin 13 (`OSC1`) and Pin 14 (`OSC2`). `C1` (`22 pF`) connects Pin 13 to `GROUND`, and `C2` (`22 pF`) connects Pin 14 to `GROUND`.
* **Why:** The PIC18 needs an accurate clock so our Timer0 1-second tick (`REQ-01`) and 9600-baud UART timing (`REQ-05`) do not drift. An external `8 MHz` crystal gives a baud-rate error of only $+0.16\%$. The two `22 pF` capacitors help the crystal start oscillating cleanly and hold a steady frequency.
* **Important Proteus setting:** Double-click `U1` and set **Processor Clock Frequency = `8MHz`** (default is `4MHz`, which would halve the baud rate and produce garbage text).

### 2.2 Master Reset Circuit (`R1` and Reset Button on Pin 1)
* **Connections:** `U1` Pin 1 (`RE3/MCLR`) connects to a T-junction: one branch goes up through `R1` (`10 kOhm`) to `POWER` (`+5 V`), and the other branch goes through the Reset push button to `GROUND`.
* **Why:** `MCLR` is an active-LOW reset pin. Normally, `R1` holds Pin 1 at `+5 V` so the PIC runs. Pressing the button pulls Pin 1 safely to `0 V` (restarting the PIC), while `R1` prevents `+5 V` from shorting directly to `GROUND`.

### 2.3 Analog Sensors (`U2` LM35 on Pin 2 & `RV1` Potentiometer on Pin 3)
* **LM35 (`U2`) Connections:** Pin 1 (top) to `POWER` (`+5 V`), Pin 3 (bottom) to `GROUND`, Pin 2 (`VOUT`, right side) to `U1` Pin 2 (`RA0/AN0`).
* **Potentiometer (`RV1`) Connections:** Top pin to `POWER` (`+5 V`), bottom pin to `GROUND`, middle wiper pin to `U1` Pin 3 (`RA1/AN1`).
* **Why:**
  * The **LM35** outputs a clean analog voltage equal to $10\text{ mV}$ per degree Celsius (so $32.0^\circ\text{C} = 320\text{ mV}$). The PIC18's 10-bit ADC turns that voltage into a number from `0` to `1023`.
  * The **potentiometer (`RV1`)** acts as a second live analog sensor (representing an auxiliary input like light or voltage) and proves our firmware properly switches (multiplexes) between two ADC channels (`AN0` and `AN1`).

### 2.4 Local Threshold Push Buttons (`R2`, `R3`, and 2 Buttons on Pins 33 & 34)
* **UP Button (`RB0`, Pin 33):** Connected to a T-junction with `R2` (`10 kOhm`) going to `POWER` (`+5 V`) and the `UP` button going to `GROUND`.
* **DOWN Button (`RB1`, Pin 34):** Connected to a T-junction with `R3` (`10 kOhm`) going to `POWER` (`+5 V`) and the `DOWN` button going to `GROUND`.
* **Why:** These are **pull-up resistors**. When a button is not pressed, the PIC pin reads `1` (`+5 V`) instead of floating randomly. When pressed, the pin reads `0` (`0 V`). Our firmware checks the buttons every `10 ms` and waits for 3 consecutive low reads (`30 ms`) to remove mechanical button bounce without using blocking delays. Also, `#pragma config PBADEN = OFF` ensures `RB0` and `RB1` start as digital inputs instead of analog pins.

### 2.5 16x2 LCD Display (`LCD1` / `LM016L` on `PORTD`)
* **Power & Contrast:** `VSS` (Pin 1), `VEE` (Pin 3), and `RW` (Pin 5) go to `GROUND`; `VDD` (Pin 2) goes to `POWER` (`+5 V`).
* **Control & 4-Bit Data:** `RS` (Pin 4) -> `RD0` (Pin 19), `E` (Pin 6) -> `RD1` (Pin 20), `D4..D7` (Pins 11–14) -> `RD4..RD7` (Pins 27–30). Pins `D0..D3` are left unconnected.
* **Why:** Running the LCD in **4-bit mode** saves 4 microcontroller pins while displaying all live information locally (`Temperature`, `Aux ADC`, `Limit`, and `OK` / `ALARM!`). Tying `RW` to `GROUND` keeps the LCD in write-only mode, which simplifies the driver.

### 2.6 Status LEDs and Buzzer Stage (`D1`, `D2`, `Q1`, `BUZ1`)
* **Green Heartbeat LED (`D1`):** `U1` Pin 15 (`RC0`) -> `R4` (`330 Ohm`) -> `D1` Anode; `D1` Cathode -> `GROUND`.
* **Red Alarm LED (`D2`):** `U1` Pin 21 (`RD2`) -> `R5` (`330 Ohm`) -> `D2` Anode; `D2` Cathode -> `GROUND`.
* **5 V Active Buzzer (`BUZ1`) via Transistor (`Q1`, `BC547`):** `U1` Pin 22 (`RD3`) -> `R6` (`1 kOhm`) -> `Q1` Base; `Q1` Emitter -> `GROUND`; `BUZ1` (`+`) -> `POWER` (`+5 V`), `BUZ1` (`-`) -> `Q1` Collector.
* **Why:**
  * The `330 Ohm` resistors limit LED current to about $9\text{ mA}$ so neither the LEDs nor the PIC pins burn out.
  * A buzzer draws more current than a PIC I/O pin should safely supply directly. Using `Q1` (`BC547`) as an electronic switch lets `RD3` supply only a tiny control current (~4 mA through `1 kOhm`), while `Q1` switches the full buzzer current safely to `GROUND`. *(In Proteus, `BUZ1` must be set to **Operating Voltage = `5V`**.)*

### 2.7 Serial & Timing Instruments (`VIRTUAL TERMINAL` & `LOGIC ANALYSER`)
* **Virtual Terminal:** `RXD` connects to `U1` Pin 25 (`RC6/TX`), configured to `9600 bps, 8N1`.
* **Logic Analyser:** `A0` connects to `U1` Pin 15 (`RC0`, 1-second heartbeat), and `A1` connects to `U1` Pin 25 (`RC6/TX`, UART transmit line).

---

## 3. LED States Explained Simply (`LED-GREEN` vs. `LED-RED`)

### Why `LED-GREEN` (`D1` on `RC0`) Blinks Every 1 Second
`LED-GREEN` is our **heartbeat indicator**. Inside `main.c`, Timer0 generates a `10 ms` interrupt, and after 100 interrupts (`1.000 s`), `flag_1s` becomes `true`. Each time `flag_1s` triggers, the PIC flips `LED_HEART_LAT = !LED_HEART_LAT` (ON for 1 s, OFF for 1 s).
* **What changes its state:** Only the 1-second Timer0 loop changes it. If `LED-GREEN` ever **stops blinking**, you immediately know the PIC18 has lost power, lost its clock, or frozen in a software hang (in which case the Watchdog Timer will reboot it within `~2 s` and blinking will resume).

### Why `LED-RED` (`D2` on `RD2`) Is ON in Our Screenshot
`LED-RED` (along with the buzzer `BUZ1`) is our **over-temperature alarm indicator**. In `docs/evidence/t02_t03_proteus_alarm_active.png`, the LM35 temperature is `32.2 C`, which is above the alarm limit of `30 C`, so the PIC sets `RD2 = 1` (Red LED ON) and `RD3 = 1` (Buzzer ON).
* **What conditions alter `LED-RED`'s state (1.0 C Hysteresis Rule):**
  1. **Turns ON:** When the alarm is currently OFF and `Temperature >= Limit` (for example, at `Limit = 30 C`, it turns ON at `30.0 C` or higher).
  2. **Stays ON (Deadband):** If temperature drops slightly below `30.0 C` (for example, to `29.5 C`), `LED-RED` **stays ON**. This $1.0^\circ\text{C}$ deadband stops the LED and buzzer from rapidly flickering ON/OFF when sensor noise sits right on the threshold.
  3. **Turns OFF:** Only when `Temperature <= Limit - 1.0 C` (for example, at `29.0 C` or lower when `Limit = 30 C`), OR if the user presses the **`UP` button (`RB0`)** to raise the limit above the current temperature by at least `1.0 C` (for example, raising `Lim` to `34 C` while temperature is `32.2 C`).

---

## 4. What `VIRTUAL TERMINAL` and `LOGIC ANALYSER` Do (Simple Explanation)

### `VIRTUAL TERMINAL` (Shows the Human-Readable Text)
Think of the Virtual Terminal as a **simulated ESP32 (or laptop serial monitor)** plugged into the PIC18's `RC6/TX` pin. Whenever the PIC sends bytes out over UART at `9600` baud, the Virtual Terminal decodes those electrical pulses into readable text lines (like `$DATA,32.2,511,30,1*0A`) so we can inspect the exact packet format and verify the XOR checksum before connecting a real ESP32.

### `LOGIC ANALYSER` (Shows the Real Electrical Pulses & Exact Timing)
While the Virtual Terminal only shows text, the Logic Analyser acts like a **high-speed digital oscilloscope** that records whether a wire is HIGH (`1`, `+5 V`) or LOW (`0`, `0 V`) over time. We use it to prove two hardware-level facts to our professor:
1. On channel **`A0` (`RC0`)**, the square wave flips cleanly every `1.000 s` (`REQ-01`).
2. On channel **`A1` (`RC6/TX`)**, a single UART bit pulse measures **`~104 us`** ($\frac{1}{9600\text{ bps}} = 104.17\ \mu\text{s}$), proving the physical baud rate is accurate (`REQ-05`).

---

## 5. Explaining Our Captured Simulation Output

### 5.1 Schematic & LCD Output (`docs/evidence/t02_t03_proteus_alarm_active.png`)
In our running simulation:
* **Inputs:** `LM35` (`U2`) is set to `32.0 C` (`320 mV`) and potentiometer `RV1` is set to `50%` (`2.50 V`).
* **How the PIC calculated `32.2 C`:** With a $5.00\text{ V}$ reference and a 10-bit ADC ($1024$ steps), each step is $\frac{5000\text{ mV}}{1024} = 4.883\text{ mV}$. At `320 mV`, the ADC outputs `66` ($\frac{320}{4.883} = 65.5 \rightarrow 66$). Our integer formula computes:
  $$T_{\times 10} = \frac{66 \times 5000 + 512}{1024} = 322 \Rightarrow 32.2^\circ\text{C}$$
  This is within $0.2^\circ\text{C}$ of the true `32.0 C` input, easily beating our $\pm 0.5^\circ\text{C}$ target (`REQ-02`).
* **How the PIC calculated `A: 511`:** At `50%`, `RV1` outputs `2.50 V`, which maps to half of `1023` (`511`).
* **LCD Display:** Shows `T:32.2C A: 511` on Line 1 and `Lim:30C ALARM!` on Line 2. Because $32.2^\circ\text{C} \ge 30^\circ\text{C}$, both `LED-RED` (`D2`) and `BUZ1` are active (`REQ-03`).

### 5.2 Virtual Terminal Output (`docs/evidence/t05_virtual_term.png`)
Every 1 second, the Virtual Terminal prints:
```text
$DATA,32.2,511,30,1*0A
```
* `$` = Start of frame.
* `DATA` = Telemetry packet tag.
* `32.2` = Temperature in degrees C (`LM35` on `AN0`).
* `511` = Auxiliary ADC count (`RV1` on `AN1`).
* `30` = Active alarm threshold in degrees C.
* `1` = Alarm state (`1` = ACTIVE, `0` = NORMAL).
* `*0A` = XOR checksum of all 18 characters in `DATA,32.2,511,30,1`:
  `0x44 ^ 0x41 ^ 0x54 ^ 0x41 ^ 0x2C ^ 0x33 ^ 0x32 ^ 0x2E ^ 0x32 ^ 0x2C ^ 0x35 ^ 0x31 ^ 0x31 ^ 0x2C ^ 0x33 ^ 0x30 ^ 0x2C ^ 0x31 = 0x0A`.

### 5.3 Logic Analyser Timing Capture (`docs/evidence/t01_logic_analyzer.png`)
*(Before capturing `t01_logic_analyzer.png`, confirm `A1` is wired to `U1` Pin 25 `RC6/TX` rather than the bottom-right ground line.)*
1. While simulation is running, open the **VSM Logic Analyser** window.
2. Turn **Capture Resolution** to **`5 uS`** (or **`10 uS`**) and **Display Scale** to **`50`**–**`100`**.
3. Click **`Capture`** right before a 1-second tick so a UART packet on `A1` is recorded.
4. Click **`Cursors`** and measure one narrow bit on `A1` to confirm **`~104 us`**, then save the screenshot as `docs/evidence/t01_logic_analyzer.png`.

---

## 6. Test Cases & Step-by-Step How to Run Them in Proteus

Use these exact steps to verify every PIC18 requirement (`REQ-01` through `REQ-07`) and demonstrate them to your professor:

### Test Case 1 (`T-01b` / `REQ-01` & `REQ-05`): 1-Second Heartbeat & `104 us` UART Timing
* **How to test:** Press Play and watch `D1` (`LED-GREEN`) toggle once every 1.0 s. Open the Logic Analyser with `A0` on `RC0` and `A1` on `RC6/TX`, set Capture Resolution to `5 uS`–`10 uS`, capture one UART burst, and measure one bit width with cursors.
* **Pass criteria:** `D1` toggles every `1.0 s` (confirmed at `1.001174 s` in `docs/evidence/t01_mplab_stopwatch.png`) and UART bit width measures `~104 us` (`docs/evidence/t01_logic_analyzer.png`).

### Test Case 2 (`T-02` / `REQ-02`): Dual-Channel ADC Sweep & LCD Accuracy
* **How to test:** Click the `+` and `-` arrows on `U2` (`LM35`) to test `20.0`, `27.0`, `35.0`, and `45.0 C`. Click the `+` and `-` arrows on `RV1` to sweep from `0%` to `50%` to `100%`.
* **Pass criteria:** LCD Line 1 tracks `LM35` within `+/- 0.5 C` (`19.5–20.5`, `26.5–27.5`, etc.) and `A:` moves smoothly from `0` to `511` to `1023`.

### Test Case 3 (`T-03` / `REQ-03`): Alarm Trip & `1.0 C` Hysteresis Release
* **How to test:** Keep `Lim:30C`.
  1. Start with `LM35` at `27.0 C` -> confirm `Lim:30C OK`, `LED-RED` OFF, buzzer silent.
  2. Click `+` on `LM35` up to `31.0 C` (`30.8 C` on LCD) -> confirm `Lim:30C ALARM!`, `LED-RED` ON, buzzer ON, UART ends in `,1*CS`.
  3. Click `-` on `LM35` down to `30.0 C` (`29.8 C` on LCD) -> confirm alarm **STAYS ON** (deadband working!).
  4. Click `-` on `LM35` down to `29.0 C` (`28.8 C` on LCD) -> confirm alarm **TURNS OFF** (`Lim:30C OK`, `LED-RED` OFF, UART ends in `,0*CS`).
* **Pass criteria:** Alarm trips at `>= 30.0 C`, holds inside `29.1–29.9 C`, and releases at `<= 29.0 C`.

### Test Case 4 (`T-04` / `REQ-04`): Debounced UP & DOWN Threshold Buttons
* **How to test:** Click the `UP` button (`RB0`) 3 times, then click the `DOWN` button (`RB1`) 2 times. (Optionally test holding `UP`/`DOWN` near the limits `10 C` and `80 C`.)
* **Pass criteria:** Each click changes `Lim` cleanly by exactly `1 C` (no double-counting from bounce), and `Lim` never drops below `10 C` or rises above `80 C`.

### Test Case 5 (`T-05` / `REQ-05`): Framed UART Packet & XOR Checksum
* **How to test:** Watch the Virtual Terminal while changing `LM35`, `RV1`, and `Lim`. Copy any printed line and verify its `*CS` value using `tools/checksum_test.c`.
* **Pass criteria:** Exactly one well-formed `$DATA,<temp>,<aux>,<lim>,<alm>*<CS>` line prints every second and its 2-digit hex checksum matches `calc_xor()` (`docs/evidence/t05_virtual_term.png`).

### Test Case 6 (`T-07` / `REQ-07`): Watchdog Timer Recovery (~2 s Reset)
* **How to test:** Temporarily uncomment the WDT test hook line in `main.c` (`if (BTN_UP_PIN == 0 && BTN_DN_PIN == 0) { while (1); }`), rebuild `.hex` in MPLAB X, and press Play in Proteus. First press `UP` a few times so `Lim` changes from `30C` to `33C`. Then click the red latch dots on **both** `UP` and `DOWN` buttons to freeze the CPU, wait `~2 seconds`, and unlatch them.
* **Pass criteria:** `LED-GREEN` stops blinking during the hang, and after `~2.0 s` the Watchdog Timer automatically resets the PIC18—proven by `Lim` returning to its boot default (`30C`) and `LED-GREEN` resuming its 1-second blink. *(Remember to re-comment the `while(1);` hook and rebuild `.hex` once this test is recorded!)*