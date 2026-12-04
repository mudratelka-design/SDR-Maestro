# SDR Maestro — v0.4.0 (Commit 12)

Five-encoder BLE **and** USB HID controller for SDR software, on an
ESP32-S3 N16R8. Twenty bindings per profile (5 encoders × turn left, turn
right, short press, long press), seven profiles, all editable from a web
page without re-flashing.

**No external libraries.** Everything comes from the ESP32 Arduino core you
already have installed. In particular this project does **not** use
`ESP32 BLE Keyboard` — that library has been unmaintained since 2021 and
does not compile against core 3.x, which is the single most common build
failure for projects like this. The replacement is `BleHidKeyboard.h/.cpp`,
about 200 lines of HID glue on the core's own BLE stack.

---

## Arduino IDE board settings

Board: **ESP32S3 Dev Module**

| Setting | Value | Why |
|---|---|---|
| Flash Size | **16MB (128Mb)** | N16R8 has 16 MB. Leaving this at 4 MB silently breaks the partition table. |
| Flash Mode | **QIO 80MHz** | The *flash* is Quad. Selecting OPI here bricks boot. |
| PSRAM | **OPI PSRAM** | The *PSRAM* is Octal (the "R8"). QSPI causes a boot loop. |
| Partition Scheme | **Maximum APP (8MB No OTA)** | Single ~7.9 MB app, no OTA, no filesystem, NVS still present. Falls back to "Huge APP (3MB No OTA)". |
| CPU Frequency | **240MHz (WiFi/BT)** | Needed for WiFi + BLE. |
| **USB Mode** | **USB-OTG (TinyUSB)** | **Required for USB HID.** See below. |
| Upload Mode | UART0 / Hardware CDC | Most forgiving. |
| USB CDC On Boot | Enabled if you use the native USB port for Serial; Disabled if you use the UART-bridge port | |

The first time you change Flash Size or partition scheme, do one upload with
**Erase All Flash Before Sketch Upload = Enabled**, then turn it back off.

### About USB Mode

`USB-OTG (TinyUSB)` is the only mode in which an ESP32-S3 can present itself
as a USB keyboard. If you leave it on `Hardware CDC and JTAG`, the sketch
**still compiles and runs perfectly** — the USB HID half compiles out via
`ARDUINO_USB_MODE` and everything goes over BLE. The web page and the serial
log both tell you which build you're running.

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

Buzzer wiring — use a **passive** piezo, not a self-oscillating "active"
buzzer (an active one ignores the frequency and just squawks):

```
GPIO21 ---[ 150R ]--- piezo (+)
                      piezo (-) --- GND
```

**Why 4 kHz:** human hearing is most sensitive around 3–4 kHz, and almost
every small piezo disc has its mechanical resonance in the same band, so
4 kHz is close to the loudest tone you can get for a given drive voltage.
If your piezo is marked with a resonant frequency (2.048, 2.7, 3.1 or
4.0 kHz are common), put that number in `BUZZER_FREQUENCY_HZ` instead — at
resonance it will be dramatically louder.

All pin choices live in `Config.h`. Set `BUZZER_ENABLED` or
`RGB_LED_ENABLED` to `false` if you don't have that part fitted.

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

Only profile 0 uses keys known to be bound in the target application.
Profiles 1–6 are deliberately consistent **starting points** — those
programs ship few keyboard shortcuts, let you reassign them, or expect the
mouse wheel for tuning, so there is no single "correct" layout to ship:

- **Encoder 1** — tuning / stepping (arrow keys, per program)
- **Encoder 2** — volume via **media keys**, which work in every program
  on every OS with no configuration at all
- **Encoder 3** — Tab / Shift+Tab, Enter, Esc
- **Encoder 4** — Page Up / Page Down, Home, End
- **Encoder 5** — `]` `[` `}` `{`

Edit any of them from the web page; defaults live in `DefaultProfiles.cpp`.

### Choosing a profile at boot

Within **5 seconds** of power-on:

- **short-press** encoder N → profile N (encoders 1–5 → profiles 0–4)
- **long-press** encoder N → profile N+5 (encoders 1–2 → profiles 5–6)
- no press → profile 0 (OpenWebRX)

Any profile can also be activated at any time from the web page.

---

## Web config page

Join WiFi **`SDR Maestro`**, password **`aaaaaaaa`**, open
**http://192.168.4.1/**.

The AP shuts down 5 minutes after boot — unless a browser is still
connected, in which case it waits for that client to disconnect first.

Each of the 20 boxes per profile takes one plain-text value:

| Form | Example |
|---|---|
| Nothing | `NONE` or blank |
| Named key | `KEY:PAGE_UP` |
| Named key + modifiers | `KEY:TAB+SHIFT`, `KEY:F5+CTRL+ALT` |
| Literal character | `CHAR:m`, `CHAR:{`, `CHAR:>` |
| Media key | `MEDIA:VOLUME_UP` |
| Raw hex code | `KEY:0x29`, `MEDIA:0xE9` |

**Column order:** Encoder │ Turn Left │ Turn Right │ Short Press │ Long Press.

**Available key names** (also listed at the bottom of the page):

- Navigation — `UP_ARROW` `DOWN_ARROW` `LEFT_ARROW` `RIGHT_ARROW`
  `PAGE_UP` `PAGE_DOWN` `HOME` `END` `INSERT` `DELETE`
- Brackets/braces — `LEFT_BRACKET` `[` · `RIGHT_BRACKET` `]` ·
  `LEFT_BRACE` `{` · `RIGHT_BRACE` `}` · `LESS_THAN` `<` ·
  `GREATER_THAN` `>`
- Other punctuation — `COMMA` `PERIOD` `SLASH` `BACKSLASH` `SEMICOLON`
  `APOSTROPHE` `GRAVE` `MINUS` `EQUAL` `PLUS` `UNDERSCORE` `COLON`
  `QUESTION` `PIPE` `TILDE`
- Editing — `ENTER` `ESC` `TAB` `SPACE` `BACKSPACE` `CAPS_LOCK`
  `PRINT_SCREEN` `SCROLL_LOCK` `PAUSE`
- Function keys — `F1` … `F12`
- Media — `VOLUME_UP` `VOLUME_DOWN` `MUTE` `PLAY_PAUSE` `STOP`
  `NEXT_TRACK` `PREV_TRACK`
- Modifiers — `SHIFT` `CTRL` `ALT` `GUI` `RSHIFT` `RCTRL` `RALT` `RGUI`

A HID keyboard has no separate `{` key: the host produces `{` from the `[`
key plus Shift. `KEY:LEFT_BRACE` handles that for you, and so does
`CHAR:{`.

Each profile page also has a **Reset to defaults** button, which erases
that profile's saved bindings from flash.

---

## USB / BLE auto-switching

Both interfaces run at once.

- **USB host attached** → key presses go out over USB HID
- **cable unplugged** → immediately back to BLE, no re-pairing, no reboot

A plain USB charger doesn't enumerate as a host, so it won't hijack the
output. Set `USB_HID_AUTO_SWITCH = false` in `Config.h` to always use BLE.

---

## Buzzer signals

| Signal | Meaning |
|---|---|
| 1 short beep | Profile 0 (default) active |
| 2 short beeps | Profile 1 active |
| 3 short beeps | Profile 2 active |
| … | one beep per profile number, plus one |
| **2 long beeps** | A BLE host connected |
| **1 long beep** | The WiFi config AP shut down |

Beeps are non-blocking — nothing in the input path stalls while the device
is chirping.

---

## RGB LED status

Exactly one status shows at a time, highest priority first:

| Priority | LED | Meaning |
|---|---|---|
| 1 | **Red, blinking** | USB host attached — output is going over USB HID |
| 2 | **Blue, steady** | BLE host connected |
| 3 | **Green, steady** | A client is connected to the config AP |
| 4 | **Green, blinking** | Config AP is up, waiting for a client |
| 5 | **Blue, blinking** | AP is off; BLE advertising and waiting |

Blue-steady outranks both green states, as specified. Blue-blinking can
only appear once the AP has shut down, which falls out of this ordering
automatically. Red outranks blue because when the cable is in, USB is the
transport actually carrying your key presses.

---

## File map

| File | Role |
|---|---|
| `SDR_Maestro.ino` | setup/loop only |
| `App.*` | Boot sequence, main loop, boot profile selection, status/beep edges |
| `Config.h` | **Every pin, timing and tunable in one place** |
| `DefaultProfiles.*` | Compiled-in layout for all 7 profiles |
| `ProfileManager.*` | Holds the 7 layouts in RAM, tracks the active one |
| `StorageManager.*` | NVS persistence (Preferences) |
| `ActionCodec.*` | The `KEY:…` / `CHAR:…` / `MEDIA:…` text format |
| `WebConfigServer.*` | AP + web UI |
| `HIDManager.*` | Chooses USB vs BLE per key press |
| `BleHidKeyboard.*` | BLE HID keyboard + media keys |
| `UsbHidTransport.*` | USB HID keyboard + media keys (TinyUSB) |
| `EncoderManager.*` | Quadrature decoding |
| `ButtonManager.*` | Debounce, short vs long press |
| `Buzzer.*` | Non-blocking beep sequencer |
| `StatusLed.*` | RGB status indicator |
| `Queue.*`, `Events.h`, `Types.h`, `Logger.*` | Plumbing |

---

## Troubleshooting

| Symptom | Fix |
|---|---|
| A knob's directions are reversed | Swap `pinA` and `pinB` for that encoder in `Config.h` |
| One click fires two events | Set `ENCODER_STEPS_PER_DETENT` to 2 |
| Clicks fire nothing | Set `ENCODER_STEPS_PER_DETENT` to 1 |
| RGB LED stays dark | Change `RGB_LED_PIN` to 38 |
| Buzzer is quiet | Use a **passive** piezo, and set `BUZZER_FREQUENCY_HZ` to its marked resonant frequency |
| USB HID does nothing | Tools ▸ USB Mode must be **USB-OTG (TinyUSB)** |
| Boot loop, `PSRAM chip not found` | PSRAM must be **OPI**, not QSPI |
| Boot loop, `invalid header: 0xffffffff` | Flash Mode must be **QIO**, not OPI |
| Silent boot loop after changing settings | Flash Size must be 16MB; re-upload with Erase All Flash enabled |
