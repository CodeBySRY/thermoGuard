# Hardware Pin Map — ThermoGuard

## 1. PIC18F4550 (40-Pin DIP, 5.0 V Logic, 8 MHz External Crystal)

| PIC Pin | Port / Name | Connected To | Direction | Notes |
| :---: | :--- | :--- | :---: | :--- |
| **1** | `RE3/MCLR` | 10 kΩ pull-up to +5 V + Reset Button to GND | Input | Hardware reset & PICkit VPP |
| **2** | `RA0/AN0` | LM35 Temperature Sensor (`Vout`, middle pin) | Analog In | `10 mV/°C` (0.1 µF cap across LM35 power) |
| **3** | `RA1/AN1` | 10 kΩ Potentiometer wiper (Aux Channel) | Analog In | Outer pins to +5 V and GND |
| **11, 32** | `VDD` | +5.0 V Rail | Power | Place 100 nF decoupling cap near pins |
| **12, 31** | `VSS` | Common GND | Ground | Connect BOTH ground pins |
| **13, 14** | `OSC1, OSC2` | 8 MHz Crystal + two 22 pF caps to GND | Clock | Keep leads short |
| **15** | `RC0` | Green Heartbeat LED -> 330 Ω -> GND | Output | Toggles every 1.000 s (`REQ-01`) |
| **19** | `RD0` | 16x2 LCD `RS` (Pin 4) | Output | Register Select |
| **20** | `RD1` | 16x2 LCD `EN` (Pin 6) | Output | Enable (tie LCD `RW` Pin 5 to GND) |
| **21** | `RD2` | Red Alarm LED -> 330 Ω -> GND | Output | HIGH when alarm active (`REQ-03`) |
| **22** | `RD3` | 1 kΩ -> BC547 Base -> 5 V Active Buzzer | Output | Emitter to GND; Buzzer between +5 V & Collector |
| **25** | `RC6/TX` | Level Shifter `HV1` (5 V side) | UART Out | 9600 bps, 8N1 (`REQ-05`) |
| **26** | `RC7/RX` | Level Shifter `HV2` (5 V side) | UART In | Reserved for Stretch S1 (`$SET`) \vert{} \vert{} **27–30** \vert{} `RD4–RD7` \vert{} 16x2 LCD `D4–D7` (Pins 11–14) \vert{} Output \vert{} 4-bit LCD data bus \vert{} \vert{} **33** \vert{} `RB0` \vert{} `UP` Push Button to GND + 10 kΩ pull-up to +5 V \vert{} Input \vert{} Active-LOW, raises limit +1 °C (`REQ-04`) \vert{} \vert{} **34** \vert{} `RB1` \vert{} `DOWN` Push Button to GND + 10 kΩ pull-up to +5 V \vert{} Input \vert{} Active-LOW, lowers limit -1 °C (`REQ-04`) \vert{} \vert{} **39, 40** \vert{} `RB6/PGC, RB7/PGD` \vert{} Left free for PICkit 3/4 ICSP \vert{} Programming \vert{} Do not attach heavy loads \vert{}  ## 2. Level Shifter (4-Channel Bidirectional BSS138 Module)  \vert{} Shifter Pin \vert{} Connected To \vert{} Purpose \vert{} \vert{} :--- \vert{} :--- \vert{} :--- \vert{} \vert{} `HV` \vert{} PIC18 `+5.0 V` Rail \vert{} High-voltage side reference \vert{} \vert{} `LV` \vert{} ESP32 `3V3` Pin \vert{} Low-voltage side reference \vert{} \vert{} `GND` (both) \vert{} Common GND \vert{} Shared voltage reference between 5 V and 3.3 V domains \vert{} \vert{} `HV1` <-> `LV1` \vert{} PIC `RC6/TX` -> ESP32 `GPIO 16 (RX2)` \vert{} Steps 5 V down to 3.3 V (protects ESP32 RX) \vert{} \vert{} `HV2` <-> `LV2` \vert{} PIC `RC7/RX` <- ESP32 `GPIO 17 (TX2)` \vert{} Steps 3.3 V up to 5 V (reserved for Stretch S1) \vert{}  ## 3. ESP32 DevKit V1 (3.3 V Logic)  \vert{} ESP32 Pin \vert{} Function \vert{} Connected To \vert{} Notes \vert{} \vert{} :--- \vert{} :--- \vert{} :--- \vert{} :--- \vert{} \vert{} **USB Port** \vert{} 5 V Power & UART0 \vert{} Laptop USB Data Cable \vert{} Supplies power & 115200 baud debug logs \vert{} \vert{} **3V3** \vert{} 3.3 V Reference \vert{} Level Shifter `LV` pin ONLY \vert{} Do not power PIC, LCD, or buzzer from here \vert{} \vert{} **GND** \vert{} Common Ground \vert{} Shared GND rail with PIC18 & Shifter \vert{} Mandatory common ground \vert{} \vert{} **GPIO 16 (`RX2`)** \vert{} UART2 Receive \vert{} Level Shifter `LV1` \vert{} Receives `$DATA,...*CS` at 9600 8N1 |
| **GPIO 17 (`TX2`)** | UART2 Transmit | Level Shifter `LV2` | Reserved for Stretch S1 |
| **GPIO 2** | Onboard Blue LED | Built-in | Toggles on every valid received frame |

## 4. Breadboard Wire Colour Code
* **Red:** +5.0 V rail
* **Orange:** +3.3 V reference
* **Black:** Common GND
* **Yellow:** UART `PIC TX -> ESP32 RX`
* **Green:** UART `ESP32 TX -> PIC RX` (Stretch S1)
* **Blue:** Analog sensor lines (`LM35`, `Potentiometer`)
* **White / Grey:** LCD bus & push buttons