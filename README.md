# SDR Maestro — v0.5.0 (Commit 13)

Five-encoder **Bluetooth (BLE) and USB** controller for SDR software, on an
ESP32-S3 N16R8. It acts as a **keyboard, media-key pad and mouse** at the
same time. Twenty bindings per profile (5 encoders × turn left, turn right,
short press, long press), seven profiles, eight macros, battery monitor —
all editable from a web page without re-flashing.

**No external libraries.** Everything comes from the ESP32 Arduino core
(BLE, USB/HID, WiFi, WebServer, Preferences). In particular this project
does **not** use `ESP32 BLE Keyboard` — unmaintained since 2021, it does not
compile against core 3.x. `BleHidKeyboard.h/.cpp` replaces it.

The sketch lives in the **`SDR_Maestro/`** folder — open
`SDR_Maestro/SDR_Maestro.ino` in Arduino IDE.

---

## What's new in 0.5.0

- **Windows 10/11 over Bluetooth** — bonding + Secure Connections added
  (Windows paired before but ignored the keys). **After flashing, remove
  "SDR Maestro" from Bluetooth devices on every PC / phone and pair again.**
- **Mouse**: left / right / middle (wheel press) / back / forward buttons,
  vertical and horizontal wheel — over BLE and USB.
- **Combos and macros**: several keys and mouse buttons at once
  (`CTRL+MOUSE:WHEEL_UP`), sequences (`CTRL+KEY:C, DELAY:50, CTRL+KEY:V`),
  8 named macros usable on any encoder event.
- **Turn speed** per encoder and profile (presses per click, clicks per
  press, acceleration).
- **Battery** on GPIO1: percentage shown on the PC / phone (BLE Battery
  Service), warnings at 50 % and 15 %.
- **Buzzer** at 1880 Hz with volume control, optional **debug click** on
  every turn / press.
- **Settings** page and a **Key map – HELP** page.

---

## Arduino IDE board settings

Board: **ESP32S3 Dev Module**, ESP32 Arduino core **3.x** (tested to compile
with 3.3.13).

| Setting | Value | Why |
|---|---|---|
| Flash Size | **16MB (128Mb)** | N16R8 has 16 MB. |
| Flash Mode | **QIO 80MHz** | The *flash* is Quad. OPI here will not boot. |
| PSRAM | **OPI PSRAM** | The *PSRAM* is Octal (the "R8"). QSPI causes a boot loop. |
| Partition Scheme | **Huge APP (3MB No OTA/1MB SPIFFS)** | The sketch is ~1.3 MB. (Newer cores don't offer "Maximum APP (8MB)" for ESP32S3 Dev Module; if yours does, it works too.) |
| CPU Frequency | **240MHz (WiFi/BT)** | Needed for WiFi + BLE. |
| **USB Mode** | **USB-OTG (TinyUSB)** | **Required for USB HID.** |
| Upload Mode | UART0 / Hardware CDC | |
| USB CDC On Boot | **Disabled** | Upload and Serial Monitor go through the UART-bridge port (CP2102/CH340). |

Use the **UART-bridge USB port** for uploading and the Serial Monitor; the
native USB port (GPIO19/20) is the HID keyboard/mouse.

The first time you change Flash Size or partition scheme, do one upload with
**Erase All Flash Before Sketch Upload = Enabled**, then turn it back off.
(That also erases saved bindings, settings and Bluetooth pairings.)

### About USB Mode

`USB-OTG (TinyUSB)` is the only mode in which an ESP32-S3 can be a USB
keyboard/mouse. With `Hardware CDC and JTAG` the sketch **still compiles and
runs** — the USB HID half compiles out and everything goes over Bluetooth.

---

## Wiring

| Function | GPIO |
|---|---|
| Encoder 1 | A=4, B=5, button=14 |
| Encoder 2 | A=6, B=7, button=15 |
| Encoder 3 | A=8, B=9, button=16 |
| Encoder 4 | A=10, B=11, button=17 |
| Encoder 5 | A=12, B=13, button=18 |
| Piezo buzzer | **21** |
| Built-in RGB LED | **48** (some boards use 38) |
| Battery voltage (ADC) | **1** (backup: 2) |

Go by the silkscreen label on the board ("21" = IO21).
Do not use 0, 3, 45, 46 (strapping), 19/20 (native USB), 26–37
(flash/PSRAM). Free: 2, 38, 39, 40, 41, 42, 47 (the future I²C OLED goes here).

### Buzzer

Passive piezo with a parallel LC tank (L = 752 mH, C = 9.52 nF →
resonance ≈ **1880 Hz**, the default). Fine-tune the frequency by ear on
the Settings page (Test beep button). A 150 Ω series resistor is optional.

```
GPIO21 ---[ 150R optional ]--- piezo (+)
                               piezo (-) --- GND
```

### Battery

One 18650 cell on a charger + 5 V boost + protection board.

```
cell B+ ---[100k]---+---[100k]--- GND
                    |     (100 nF across the lower 100k)
                  GPIO1
```

**Measure the cell (B+), never the 5 V output** — that reads 5 V the whole
time the boost converter runs. Never connect B− straight to ground (the
protection MOSFETs sit there).

---

## Profiles

| # | Name | Notes |
|---|---|---|
| 0 | OpenWebRX | The original, verified layout |
| 1 | SDRuno | |
| 2 | SDRangel | |
| 3 | SDR++ | |
| 4 | SDR Console | |
| 5 | HDSDR | |
| 6 | CubicSDR | |

Profiles 1–6 are consistent **starting points**:

- **Encoder 1** — tuning (arrow keys, per program)
- **Encoder 2** — volume via **media keys** (works everywhere)
- **Encoder 3** — Tab / Shift+Tab, Enter, Esc
- **Encoder 4** — Page Up / Page Down, Home, End
- **Encoder 5** — `]` `[` `}` `{`

Tip: SDR++ and several others tune with the **mouse wheel** — try
`MOUSE:WHEEL_UP` / `MOUSE:WHEEL_DOWN` on encoder 1 (with the mouse pointer
over the waterfall).

### Choosing a profile at boot

Within **5 seconds** of power-on:

- **short-press** encoder N → profile N−1 (encoders 1–5 → profiles 0–4)
- **long-press** encoder 1 or 2 → profile 5 or 6
- no press → profile 0 (OpenWebRX)

The active profile is not remembered across reboots (by design). It can be
switched any time from the web page.

---

## Web config page

Join WiFi **`SDR Maestro`**, password **`aaaaaaaa`**, open
**http://192.168.4.1/**.

The AP shuts down 5 minutes after boot (configurable, 0 = never) — unless a
browser is still connected, then it waits for that client to disconnect.

| Page | What |
|---|---|
| Home | output (USB / BLE), battery %, activate / edit profiles |
| Profile (Edit) | 5 × 4 binding boxes + turn speed per encoder |
| Macros | 8 macros, each a name + up to 8 steps |
| Settings | buzzer, debug click, battery, encoders, AP timeout, LED, USB |
| Key map – HELP | every key / character / media / mouse name with HID codes |

### Binding format

Each box holds **steps separated by commas** (played one after another);
inside a step, parts joined with **`+`** are pressed **together**.

| Form | Example |
|---|---|
| Nothing | `NONE` or blank |
| Named key | `KEY:PAGE_UP` (or just `PAGE_UP`) |
| Key + modifiers | `KEY:TAB+SHIFT`, `CTRL+KEY:C`, `CTRL+ALT+KEY:DELETE` |
| Several keys at once | `KEY:A+KEY:B` (up to 3 keys + modifiers) |
| Literal character | `CHAR:m`, `CHAR:{`, `CHAR:,` |
| Media key | `MEDIA:VOLUME_UP` |
| Mouse | `MOUSE:LEFT`, `MOUSE:BACK`, `MOUSE:WHEEL_UP`, `CTRL+MOUSE:WHEEL_DOWN` |
| Pause | `DELAY:100` (ms, max 5000) |
| Macro | `MACRO:1` … `MACRO:8` |
| Sequence | `CTRL+KEY:C, DELAY:50, CTRL+KEY:V` (max 4 steps per box) |
| Raw code | `KEY:0x29`, `MEDIA:0xE9` |

Modifiers: `SHIFT` `CTRL` `ALT` `GUI` (`WIN`) `RSHIFT` `RCTRL` `RALT` `RGUI`.
Mouse: `LEFT` `RIGHT` `MIDDLE` `BACK` `FORWARD` `WHEEL_UP` `WHEEL_DOWN`
`WHEEL_LEFT` `WHEEL_RIGHT`. The full list is on the **Key map – HELP** page.

A box that can't be understood is marked red and **nothing is saved** until
it's fixed.

**Keyboard layout:** the device sends key *positions* of a **US English**
keyboard. Letters, digits, arrows, F-keys etc. work with any layout, but
punctuation follows the layout set on the computer — with a Slovak layout
`KEY:LEFT_BRACKET` types `ú`. Add *English (US)* as a second input language
if your SDR program needs bracket shortcuts.

### Turn speed (per encoder, per profile)

- **Presses per click** — ×1…×20 presses per detent (bigger tuning steps)
- **Clicks per press** — 1…10 detents needed for one press (finer, slower)
- **Acceleration** — fast turning sends 2× / 4× as many presses
- "copy to all profiles" checkbox applies the values everywhere

---

## Battery

- Measured every 0.5 s (16 samples averaged, smoothed), converted to % with
  an 18650 curve (4.20 V = 100 %, 3.30 V = 0 %).
- Reported over **Bluetooth** with the standard Battery Service — Windows
  and Android show the % next to "SDR Maestro". Over USB a battery report
  is sent too (Linux shows it; Windows/Android ignore it).
- **Warnings** at **50 %** (2 short + 1 long beep) and **15 %** (3 long
  beeps), each with an immediate Bluetooth battery update. Levels, beep and
  divider calibration are on the Settings page. 5 % hysteresis, so it does
  not repeat while the level hovers.
- No cell connected (USB power only) → shown as "no battery detected", no
  warnings.
- While charging the voltage (and %) reads higher than the real charge.

---

## USB / BLE auto-switching

Both interfaces run at once.

- **USB host attached** → output goes over USB HID
- **cable unplugged** → immediately back to BLE, no re-pairing

A plain USB charger doesn't enumerate as a host. Untick "Use USB…" on the
Settings page to always use Bluetooth.

The ESP32 remembers up to **3** Bluetooth hosts.

---

## Buzzer signals

| Signal | Meaning |
|---|---|
| 1 short beep | Profile 0 (default) active |
| 2 short beeps | Profile 1 active |
| … | one beep per profile number, plus one |
| **2 long beeps** | A BLE host connected |
| **1 long beep** | The WiFi config AP shut down |
| **2 short + 1 long** | Battery at the first warning level (50 %) |
| **3 long beeps** | Battery at the second warning level (15 %) |
| tiny click | every turn / press — only with "Debug click" on (Settings) |

---

## RGB LED status

| Priority | LED | Meaning |
|---|---|---|
| 1 | **Red, blinking** | USB host attached — output goes over USB HID |
| 2 | **Blue, steady** | BLE host connected |
| 3 | **Green, steady** | A client is connected to the config AP |
| 4 | **Green, blinking** | Config AP is up, waiting for a client |
| 5 | **Blue, blinking** | AP is off; BLE advertising and waiting |

---

## File map (`SDR_Maestro/`)

| File | Role |
|---|---|
| `SDR_Maestro.ino` | setup/loop only |
| `App.*` | Boot sequence, main loop, boot profile selection, status/beep edges |
| `Config.h` | Pins, sizes and **factory defaults** of every setting |
| `Settings.*` | Web-editable device settings (stored in flash) |
| `DefaultProfiles.*` | Compiled-in layout for all 7 profiles |
| `ProfileManager.*` | Profiles, turn tuning and macros in RAM; active profile |
| `StorageManager.*` | NVS persistence (Preferences); converts v0.4 bindings |
| `ActionCodec.*` | The `KEY:…` / `CHAR:…` / `MOUSE:…` / `MACRO:…` text format |
| `WebConfigServer.*` | AP + web pages |
| `HIDManager.*` | USB vs BLE routing, plays bindings and macros |
| `HidCodes.*` | Key / media / mouse codes, `CHAR:` table |
| `BleHidKeyboard.*` | BLE HID keyboard + media + mouse + battery |
| `UsbHidTransport.*` | USB HID keyboard + media + mouse + battery (TinyUSB) |
| `ActionManager.*` | Events → bindings, turn speed, debug click |
| `EncoderManager.*` | Quadrature decoding (pin-change interrupt) |
| `ButtonManager.*` | Debounce, short vs long press |
| `BatteryMonitor.*` | Battery voltage, %, warnings |
| `Buzzer.*` | Non-blocking beep sequencer with volume |
| `StatusLed.*` | RGB status indicator |
| `Queue.*`, `Events.h`, `Types.h`, `Logger.*`, `Version.h` | Plumbing |

---

## Troubleshooting

| Symptom | Fix |
|---|---|
| Windows: paired but no keys | Remove "SDR Maestro" in Windows Bluetooth settings and pair again (needed once after 0.5.0). Check Device Manager → Human Interface Devices / Keyboards for "HID Keyboard Device". |
| Brackets type other characters | The PC keyboard layout isn't US — see "Keyboard layout" above |
| A knob's directions are reversed | Swap `pinA` and `pinB` for that encoder in `Config.h` |
| One click fires two events | Settings → Encoder steps per click = 2 |
| Clicks fire nothing | Settings → Encoder steps per click = 1 |
| RGB LED stays dark | Change `RGB_LED_PIN` to 38 in `Config.h` |
| Buzzer is quiet | Passive piezo only; sweep the frequency 1800–2000 Hz on the Settings page |
| Battery % wrong | Measure the cell, then adjust the divider ratio on the Settings page |
| USB HID does nothing | Tools ▸ USB Mode must be **USB-OTG (TinyUSB)** |
| Boot loop, `PSRAM ID read error` | PSRAM must be **OPI**, not QSPI |
| Boot loop, `invalid header: 0xffffffff` | Flash Mode must be **QIO**, not OPI |
| Silent boot loop after changing settings | Flash Size must be 16MB; re-upload with Erase All Flash enabled |
