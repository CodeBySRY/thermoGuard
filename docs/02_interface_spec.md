# Interface Control Specification — ThermoGuard

## 1. Physical & Serial Link (PIC18 <-> ESP32)

| Parameter | Specification | Notes |
| :--- | :--- | :--- |
| **Protocol** | Asynchronous UART (`8N1`) | 1 Start bit, 8 Data bits, No parity, 1 Stop bit |
| **Baud Rate** | `9600 bps` | Nominal bit period = `104.17 µs` |
| **PIC18 Clock & BRG** | `Fosc = 8 MHz`, `BRG16 = 1`, `BRGH = 1`, `SPBRG = 207` | Actual baud = `9615.4 bps` (**+0.16% error**) |
| **Voltage Shifting** | 5.0 V (PIC18) <-> 3.3 V (ESP32) via BSS138 module | Protects ESP32 RX; satisfies PIC `RC7` Schmitt Trigger |
| **Pin Mapping (Core)** | PIC `RC6/TX` (Pin 25) -> Shifter -> ESP32 `GPIO 16/RX2` | Plus mandatory common `GND` |
| **Pin Mapping (S1)** | ESP32 `GPIO 17/TX2` -> Shifter -> PIC `RC7/RX` (Pin 26) | Reserved for Stretch S1 two-way control |

## 2. Serial Frame Format (`ThermoGuard v1.0`)

### Core Telemetry Frame (PIC18 -> ESP32, 1 Hz)
```text
$DATA,<temp>,<aux>,<limit>,<alarm>*<CS>\r\n
```
* **Typical Length:** `24 bytes` (e.g., `$DATA,27.5,512,30,0*0B\r\n`).
* **Transmission Time:** `24 bytes × 10 bits / 9600 bps = 25.0 ms` (2.5% link utilization).

| Field | Type | Valid Range | Example | Description |
| :--- | :--- | :--- | :--- | :--- |
| `$` | Delimiter | Fixed ASCII `0x24` | `$` | Start-of-frame marker (resets parser) |
| `DATA` | Tag | Fixed string | `DATA` | Telemetry message identifier |
| `<temp>` | Fixed 1-dec | `0.0` to `150.0` | `27.5` | LM35 temperature in °C |
| `<aux>` | Integer | `0` to `1023` | `512` | Raw 10-bit ADC value from potentiometer (`AN1`) |
| `<limit>` | Integer | `10` to `80` | `30` | Active alarm threshold in °C |
| `<alarm>` | Flag | `0` or `1` | `0` | `0` = Normal, `1` = Alarm Active |
| `*<CS>` | Hex Byte | `00` to `FF` | `*0B` | Uppercase 2-digit hex XOR checksum |
| `\r\n` | Terminator | `0x0D 0x0A` | `\r\n` | Receivers accept either `\r` or `\n` |

### Stretch S1 Command Frames (Reserved — Post-M1)
* **ESP32 -> PIC18:** `$SET,<limit>*<CS>\r\n` (e.g., `$SET,35*68\r\n`, `$SET,25*69\r\n`)
* **PIC18 -> ESP32:** `$ACK,<limit>*<CS>\r\n` (e.g., `$ACK,35*63\r\n`, `$ACK,25*62\r\n`)
* **PIC RX Implementation Rule (Defect Fixes 1 & 2):** When enabling RX for S1, `uart_rx_isr_handler()` must read `RCREG` **first** to clear `RCIF`, check/clear `OERR`, and accept **either `\r` or `\n`** as end-of-line.

## 3. XOR Checksum Algorithm & Worked Example
Initialize `cs = 0`. XOR every byte strictly between `$` and `*` (excluding `$` and `*`).

**Worked Example:** Payload = `DATA,27.5,512,30,0`
* `0x44 ('D') ^ 0x41 ('A') ^ 0x54 ('T') ^ 0x41 ('A') ^ 0x2C (',') ^ 0x32 ('2') ^ 0x37 ('7') ^ 0x2E ('.') ^ 0x35 ('5') ^ 0x2C (',') ^ 0x35 ('5') ^ 0x31 ('1') ^ 0x32 ('2') ^ 0x2C (',') ^ 0x33 ('3') ^ 0x30 ('0') ^ 0x2C (',') ^ 0x30 ('0') = 0x0B`
* Result: **`$DATA,27.5,512,30,0*0B\r\n`**

## 4. Error Handling & Offline Logic
* **Resynchronisation:** Bytes received before `$` are discarded. A `$` arriving mid-frame resets the buffer index to `0`.
* **Line Terminator:** Both `\r` and `\n` complete a frame (ensures compatibility with Proteus Virtual Terminal and Wokwi Serial Monitor).
* **Buffer Overflow:** Lines exceeding 63 characters before termination are discarded and the parser returns to waiting for `$`.
* **Checksum Failure (`REQ-06`):** Frame is rejected without modifying `sharedData`; `bad_cs` counter increments.
* **Node Offline (`REQ-09`):** If `millis() - last_rx_ms > 3500`, `/data` reports `"online": false` and the dashboard shows `NODE OFFLINE`.

## 5. ESP32 HTTP / JSON Interface (SoftAP `http://192.168.4.1`)

| Method & Path | Response Type | Purpose |
| :--- | :--- | :--- |
| `GET /` | `text/html` (`200 OK`) | Live dashboard (polls `/data` every 1000 ms) |
| `GET /data` | `application/json` (`200 OK`) | Machine-to-machine telemetry & gateway health |

**Exact `GET /data` JSON Schema:**
```json
{
  "online": true,
  "temp_c": 27.5,
  "aux": 512,
  "limit_c": 30,
  "alarm": 0,
  "free_heap": 218432,
  "bad_cs": 0
}
```