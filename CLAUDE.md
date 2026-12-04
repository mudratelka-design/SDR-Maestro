# CLAUDE.md — SDR Maestro

Handover file for Claude Code. **Read this whole file before changing anything.**
It collects everything from the claude.ai Project "SDR-MAESTROv1": the owner's
instructions, his to-do prompts, design decisions, hardware facts, board
settings, lessons learned and open issues.

---

## 1. What the project is

**SDR Maestro** is a hand-built controller box: an **ESP32-S3 N16R8** with
**5 rotary encoders** that acts as a **keyboard (HID)** for a PC or an Android
phone. It "presses keys" so the owner can control SDR software by turning
knobs. Main target: **OpenWebRX** (web SDR receiver driven by keyboard
shortcuts); profiles exist for other SDR programs too.

- Board: ESP32-S3 N16R8 (16 MB **Quad** flash, 8 MB **Octal** PSRAM)
- Transport: **BLE HID** (main) + **USB HID via TinyUSB** (used automatically
  when a USB host is attached; falls back to BLE when unplugged)
- Toolchain: **Arduino IDE**, ESP32 Arduino core **3.x**
- Current firmware: **v0.5.0 (Commit 13)** — branch `claude/v0.5.0`
  (v0.4.1 / Commit 12a imported unchanged on `claude/new-session-b0uczc`)
- Next change: **Commit 14 / v0.6.0**
- Sketch folder: **`SDR_Maestro/`** in the repo root (README, CHANGELOG,
  LICENSE, CLAUDE.md stay in the root)

---

## 2. Owner's standing instructions (verbatim from the Project)

> Follow pre-coded sketch structure, fix errors, dependencies...
> You can decide somehow improve, upgrade, change CODE, structure, even
> libraries, do what is needed to make it possible COMPILE (Arduino IDE)
>
> note:
> Include 5 pcs. encoders.
> Each encoder have 4 possible buttons: turnLeft, turnRight, short press,
> long press. (I define buttons later)
>
> PS: users often mentioned problems: library "ESP32 BLE Keyboard"

What this means in practice:

- **It must compile in Arduino IDE.** That is the top rule.
- **Never use the "ESP32 BLE Keyboard" library** (T-vK). The project has its
  own `BleHidKeyboard` built on the BLE classes bundled with the ESP32 core.
- **No external libraries so far.** Everything uses what ships with the ESP32
  core (BLE, WiFi, WebServer, Preferences, USB/USBHID). Add a library only when
  really needed (e.g. **U8g2** for the future OLED) and document it in the
  README and changelog.
- Keep the existing file/class structure; improve it, don't throw it away.
- You may change code, structure and libraries if it is needed to compile or
  clearly makes things better.

### About the owner (Marek)
- Lives in Slovakia; hobbyist; former network/server admin.
- Often talks by **voice transcription**: messages are short and sometimes
  imprecise. Don't over-interpret wording; if unsure, ask **one** short question.
- Prefers **short, direct answers** in plain words. Mixing Slovak and English is fine.

---

## 3. Owner's to-do prompts (from "SDR Maestro – Notes and Next Steps")

These are the owner's own words, lightly cleaned up. This is the work queue.

### Keep in mind
- In a **second branch** (later, not now), an **I2C OLED display** will be
  added (owner wrote "SSH1106 ?" → he means **SH1106**).
- The OLED must be able to **show battery voltage**.
- **50 % and 15 % remaining battery → notification via Bluetooth.**

### Next, in this order
1. **Battery:** GPIO1 voltage measurement + Bluetooth battery reporting +
   (later) value on the display.
2. **Add HID mouse (USB and Bluetooth): scroll wheel.**

### "Ability ADD" (features to add)
- Change the web UI: **more configurable options**; combinations of several
  buttons pressed at once (**macro**).
- Add **mouse left, right, wheel-press buttons and forward/back scroll**, with
  the ability to combine them like a macro.
- Options to change **rotation speed / step value** of every encoder
  (turn L-R) **in all profiles**.
- Option to **map macros onto encoders** (left, right, short or long).
- On the web config page add an **"All characters MAP table – HELP"**.
- **Extra debugging ON/OFF switch for the buzzer** (beep on every button,
  rotate, press), at about **50 % volume** if possible.
- **Everything configurable via the web browser.**

### Battery firmware details (from the firmware notes)
- Voltage divider **2 × 100 kΩ** (+ 100 nF across the lower resistor) from
  cell **B+** to ADC pin **GPIO1** (ADC1_CH0). GPIO2 is the backup pin.
  Battery voltage = 2 × pin voltage.
- **Measure the battery itself (B+), never the 5 V pin** — it always reads
  5 V while the boost converter runs.
- **Main channel is Bluetooth:** report battery level with the **BLE Battery
  Service (0x180F, Battery Level 0x2A19)** so the PC/phone shows the percentage.
  Mirror it on USB HID if practical.
- **Low-battery alerts over Bluetooth at 50 % and 15 %.**
- Battery on the web config page: **optional, low priority** (page is rarely used).
- Suggested implementation: average several ADC samples
  (`analogReadMilliVolts`), use an 18650 voltage→% curve (≈4.2 V = 100 %,
  ≈3.3 V = 0 %), hysteresis so alerts don't repeat; a short buzzer pattern as a
  local alert is a reasonable extra.

---

## 4. Open issues (check / fix first)

> **Status after Commit 13 (v0.5.0):** items 1 and 3 are done; item 2 has a
> fix that still needs testing on Windows hardware (core's NimBLE stack
> starts with `sm_bonding = 0`; Commit 13 enables bonding + Secure
> Connections and adds the keyboard LED output report — the host must
> remove and re-pair the device). The battery, mouse, macros, turn speed,
> debug click, key-map help and settings page from section 3 are all in
> v0.5.0. Remaining from section 3: the OLED display (second branch).

1. **Bracket characters `[ ] { }` — patch incomplete.**
   `BleHidKeyboard.h` got `LEFT_BRACKET = 0x2F`, `RIGHT_BRACKET = 0x30`, but the
   matching `else if` branches in `HidKey::fromChar()` in `BleHidKeyboard.cpp`
   may be missing. `[`/`{` share 0x2F, `]`/`}` share 0x30; `{` and `}` need
   Left Shift. Finish it, and make sure `ActionCodec` and the USB path handle
   them too.
2. **Windows 10 over BLE: pairs, but sends no keystrokes** (Android works fine).
   Likely Windows binds it as a generic BLE device instead of a keyboard.
   Review the HID report map, GAP appearance (0x03C1 = keyboard), security /
   bonding settings, HID Information and Protocol Mode characteristics, and
   report-reference descriptors for Windows compatibility. Owner was going to
   check Device Manager for "HID Keyboard Device" under Human Interface Devices.
   Silent pairing (no PIN) is normal on both platforms.
3. **Buzzer frequency:** set `BUZZER_FREQUENCY_HZ` in `Config.h` to **1880**
   (see section 6). Owner said he'd do it himself — check what the repo has.

---

## 5. Arduino IDE board settings (N16R8)

| Setting | Value |
|---|---|
| Board | ESP32S3 Dev Module |
| Flash Size | **16MB (128Mb)** |
| Flash Mode | **QIO 80MHz** — flash is quad; OPI flash mode will not boot |
| PSRAM | **OPI PSRAM** — R8 = octal PSRAM; QSPI here causes PSRAM errors / boot loops |
| Partition Scheme | **Huge APP (3MB No OTA/1MB SPIFFS)** (`huge_app`). Core 3.3.13 offers no "Maximum APP (8MB)" for ESP32S3 Dev Module; sketch is ~1.3 MB |
| CPU Frequency | 240MHz (WiFi/BT) |
| USB Mode | **USB-OTG (TinyUSB)** — needed for USB HID (since Commit 12) |
| Upload Mode | UART0 / Hardware CDC |
| USB CDC On Boot | Disabled |

- **Flash and use Serial Monitor through the separate UART-bridge USB port**
  (CP2102/CH340). The native USB port (GPIO19/20) is the HID keyboard.
- Note: the older board-settings research doc in the Project recommends
  "USB Mode = Hardware CDC and JTAG". That was **before** USB HID was added.
  Since Commit 12 it is USB-OTG (TinyUSB). With Hardware CDC the sketch still
  compiles; the USB HID part compiles out (guarded by `ARDUINO_USB_MODE`) and
  everything goes over BLE. **Both modes must keep compiling.**
- The first upload after changing flash size/partitions: enable
  "Erase All Flash Before Sketch Upload" once.
- NVS/Preferences (key bindings) has its own partition in every scheme.
- Common boot failures: wrong Flash Mode (OPI) → `invalid header`; wrong PSRAM
  (QSPI) → `PSRAM ID read error`; Flash Size not matching the partition
  scheme → silent boot loop.

---

## 6. Hardware and pin map (from `Config.h`)

Go by the **silkscreen label** on the board ("21" = IO21), not by counting pins.

| Function | GPIO |
|---|---|
| Encoder 1 | A=4, B=5, button=14 |
| Encoder 2 | A=6, B=7, button=15 |
| Encoder 3 | A=8, B=9, button=16 |
| Encoder 4 | A=10, B=11, button=17 |
| Encoder 5 | A=12, B=13, button=18 |
| Passive piezo buzzer | 21 |
| Built-in WS2812 RGB LED | 48 (some boards 38); driven with core `rgbLedWrite()` |
| Battery voltage (ADC) | **1** (planned); backup 2 |

- Do not use: 0, 3, 45, 46 (strapping), 19/20 (native USB), 26–37 (flash/PSRAM).
- **Free pins:** 2, 38, 39, 40, 41, 42, 47 → the I2C OLED will go here later.
- ADC works with WiFi on only on GPIO1–10 (ADC1), so battery stays on GPIO1.
- Encoder modules have onboard pull-ups → `pinMode(pin, INPUT)`
  (use `INPUT_PULLUP` for bare encoders).
- `ENCODER_STEPS_PER_DETENT = 4` (try 2 or 1 if one click gives wrong counts).
- Buttons: debounce 30 ms, long press 800 ms.

### Buzzer
- Passive piezo with a parallel LC tank: L = 752 mH, C = 9.52 nF →
  resonance **≈ 1880 Hz** (old default 4000 Hz). Sweep 1800–2000 Hz by ear for the loudest point.
- The 150 Ω series resistor is optional (only trims volume).
- Beep lengths: short 90 ms, long 500 ms, gap 130 ms.

### Power (hardware already decided)
- One 18650 cell on a combined charger + 5 V boost + DW01A/8205A protection
  board. Slide switch on the module's SW pads (charging still works when off).
- Charging input comes from the ESP32 board's USB VBUS through a Schottky diode.
- B− must never be connected to ground directly (protection MOSFETs sit there).

### Future display (second branch)
- **SH1106 1.3" 128×64 I2C OLED** (plug-and-play), or **SSD1309 2.42"**
  (bigger; buy the I2C version or move resistors). Library: **U8g2**.
- Show: active profile, battery voltage / %, status lines.
- Dark background, low brightness, screen timeout after knob inactivity
  (OLED ≈ 10–40 mA vs ESP32 with BLE ≈ 50–100 mA).

---

## 7. Firmware architecture (as of v0.4.1)

Sketch folder must be named **`SDR_Maestro`** (same as `SDR_Maestro.ino`),
otherwise Arduino IDE refuses to open it.

Main modules (check the repo for the exact list):

- `Config.h` — pins, timings, WiFi AP, buzzer, LED, feature flags
- `Version.h` — commit number, semver, changelog
- `Types.h` — `KeyAction`, `KeyType` (`enum class : uint8_t`), event types
- `App.h/.cpp` — startup sequence, boot profile selection, main loop
- `EncoderManager`, `ButtonManager`, `EventQueue` — inputs → events
- `ActionManager` — event → key action for the active profile
- `HIDManager` — sends to USB if a host is attached, otherwise BLE
  (`USB_HID_AUTO_SWITCH = true`)
- `BleHidKeyboard.h/.cpp` — own BLE keyboard + consumer (media) keys
- `UsbHidKeyboard.h/.cpp` — TinyUSB keyboard + consumer, guarded by
  `ARDUINO_USB_MODE`; USB events START/RESUME/STOP/SUSPEND track the host
- `ProfileManager` — all profiles in RAM, NVS overlay
- `StorageManager` — Preferences/NVS; key per event like `p1_2_3`, value
  3 bytes (type, key, modifier); a flag per profile marks it as customized
- `DefaultProfiles.cpp` — built-in default bindings
- `ActionCodec` — text format for bindings: `KEY:UP_ARROW`, `KEY:SHIFT+TAB`,
  `CHAR:m`, `MEDIA:VOLUME_UP`, `NONE`
- `WebConfigServer` — WiFi AP + web page
- `Logger`, buzzer, RGB status LED

### Added in Commit 13 (v0.5.0)
- `Settings.*` (web-editable `DeviceSettings`, NVS key `settings`),
  `BatteryMonitor.*`, `HidCodes.*` (HidKey/HidMediaKey/HidMouse/report IDs).
- `Types.h`: `ActionStep` (8 bytes: type, modifiers, 3 keys, mouse buttons,
  wheel, pan; Media/Delay/Macro use a 16-bit value), `Binding` (4 steps),
  `Macro` (name + 8 steps), `EncoderTuning`, `EventSlot` order
  (turn left, turn right, short, long).
- NVS keys: `prof0..prof6` (blob v2: bindings + tunings), `macros`,
  `settings`; legacy `p<prof><c|w|s|l><enc>` 3-byte keys are read once and
  removed on the next save.
- BLE runs on the core's **NimBLE** stack in 3.3.x (S3). Bonds persist in
  NVS (max 3).
- Text format: see `ActionCodec.h` (`,` = sequence, `+` = together,
  `CHAR:x` takes one literal char, even `,` or `+`).
- Host unit test of the codec is easy: compile `ActionCodec.cpp`,
  `HidCodes.cpp` with the core's `WString.cpp` and a tiny `Arduino.h` stub.

### Behaviour
- **7 profiles:** 0 OpenWebRX (the verified layout), 1 SDRuno, 2 SDRangel,
  3 SDR++, 4 SDR Console, 5 HDSDR, 6 CubicSDR. Profiles 1–6 are consistent
  starting points: Enc1 tuning (arrows), Enc2 volume (media keys),
  Enc3 Tab / Shift+Tab / Enter / Esc, Enc4 PgUp / PgDn / Home / End,
  Enc5 `] [ } {`.
- **Boot profile pick (first 5 s after power-on):** short-press encoder N →
  profile N−1 (encoders 1–5 → profiles 0–4); long-press encoder 1–2 →
  profiles 5–6; no press → profile 0. Leftover events are drained afterwards.
  The active profile is not saved across reboots (by design).
- **Web config:** WiFi AP `SDR Maestro`, password `aaaaaaaa`,
  open http://192.168.4.1/. Pages: Home, Profile edit (5 × 4 bindings +
  turn speed), Macros, Settings, Key map – HELP. The AP turns off after
  the configured minutes (default 5, 0 = never); if a browser is still
  connected, it waits until that client disconnects.
- **Keyboard layout:** codes are US-layout key positions; on a Slovak
  layout punctuation differs (`[` → `ú`). Documented on the help page.
- BLE name `SDR Maestro`; USB product "SDR Maestro".

---

## 8. Lessons learned (don't repeat these bugs)

1. **BLE boot crash:** `BLEHIDDevice::manufacturer(String)` crashes at boot
   (Guru Meditation / LoadProhibited) because `m_manufacturerCharacteristic`
   is never initialised. Use `hid->manufacturer()->setValue(...)`.
2. For USB, raw HID usage codes go through a hand-built report, not
   `USBHIDKeyboard::write()` (that takes ASCII only and can't send F7, PgUp, …).
3. Blocking loops (e.g. boot profile window) need `delay()`/yield, or the
   watchdog fires.
4. Silent BLE pairing (no PIN) is normal on Windows and Android.
5. `Preferences::getBytes()` returns 0 when the key is missing — check the
   returned length.
6. The core's BLE (NimBLE on S3 in 3.3.x) starts with bonding OFF. Windows
   needs bonding for HID — always create `BLESecurity` with
   `ESP_LE_AUTH_REQ_SC_BOND` + `ESP_IO_CAP_NONE`.
7. Code called from a GPIO interrupt must be `IRAM_ATTR` and touch only
   DRAM data (`DRAM_ATTR` for const tables) and registers (`REG_READ`) —
   no `digitalRead()` — or it crashes while NVS writes to flash.
8. Escape every value put into the web page's HTML (`CHAR:'` broke forms).

---

## 9. How to work (rules for Claude Code)

- **Every change must still compile in Arduino IDE** with the settings in
  section 5, in **both** USB modes. If possible, check with `arduino-cli`:
  ```
  arduino-cli core install esp32:esp32
  arduino-cli board details -b esp32:esp32:esp32s3   # check option names
  arduino-cli compile --fqbn "esp32:esp32:esp32s3:FlashSize=16M,FlashMode=qio,PSRAM=opi,PartitionScheme=huge_app,USBMode=default" SDR_Maestro
  arduino-cli compile --fqbn "esp32:esp32:esp32s3:FlashSize=16M,FlashMode=qio,PSRAM=opi,PartitionScheme=huge_app,USBMode=hwcdc" SDR_Maestro
  ```
- In the cloud container `downloads.arduino.cc` is blocked, but GitHub is
  reachable: download arduino-cli from its GitHub release, the ESP32 index
  from `raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`,
  and the core zip / `esp-x32` toolchain / `esp32s3-libs` / esptool from
  the GitHub URLs in that index; unpack them under
  `~/.arduino15/packages/esp32/{hardware/esp32/<ver>,tools/<name>/<ver>}`.
  Stub `~/.arduino15/package_index.json` (builtin + arduino:dfu-util tools,
  empty dirs) and an empty `library_index.json`. ctags: a stub that prints
  nothing is fine as long as the `.ino` only has `setup()` / `loop()`.
  ```
  ```
- If the real toolchain isn't available, at least syntax-check with stub
  headers for Arduino/BLE/WiFi/WebServer/Preferences/USB:
  `g++ -std=gnu++17 -fsyntax-only -I stubs -I SDR_Maestro SDR_Maestro/*.cpp`
  (a full link also needs `stubs/Arduino.cpp`).
- **Versioning:** each change = new commit number + semver bump in
  `Version.h` with a changelog entry; every file header has
  `Commit:` / `Version:` lines.
- Keep `README.md` up to date (wiring, profiles, web page, board settings).
- Work on a branch and open a pull request; the owner tests on hardware,
  then merges.
- One feature per pull request where possible, so the owner can test step by step.
- Explain changes to the owner briefly and in plain words, and tell him
  exactly what to test on the device.
