# CHANGELOG.md

# Changelog

## Commit 6

### Added

- Hardware configuration for 5 rotary encoders.
- Centralized GPIO configuration in `Config.h`.
- Support for multiple encoders.
- Button debounce.
- Long press detection infrastructure.
- Encoder identification added to events.

### Notes

- Long press events are generated but are not yet assigned to any action.
- Encoder modules are configured for external onboard pull-up resistors.






## Commit 7

### Fixed

- Unified include hierarchy.
- Fixed global instance declarations.
- Fixed build dependencies.
- Fixed module initialization order.
- Fixed configuration sharing.
- Fixed queue visibility.
- Fixed profile access.
- Fixed HID attachment.

### Ready

- ESP32 Arduino Core 3.3.11
- Five rotary encoders
- Bluetooth HID
- First hardware compilation
- First hardware upload



## Commit 9

### Changes vs. the "fixed" skeleton this was based on:
  
  - Removed the dependency on the external "ESP32 BLE Keyboard" library
    (unmaintained, doesn't compile on ESP32 core 3.x). BLE HID keyboard +
    media-key support is now implemented directly on top of the BLE
    classes bundled with ESP32 Arduino core 3.x itself - see
    BleHidKeyboard.h/.cpp. Nothing extra to install.
  - Reworked the action/profile pipeline: each of the 5 encoders x 4
    events (turnRight, turnLeft, short press, long press) now maps
    directly to a KeyAction (a HID key or media key) via
    OpenWebRXProfile.cpp, instead of going through an intermediate
    "ActionType" enum that only had a few cases wired up in HIDManager.
  - Fixed ButtonManager double-firing both the short-press AND the
    long-press action on every long hold.
  - Reworked EncoderManager to decode both quadrature pins with a
    transition table (rejects bounce, counts full detents) instead of
    only watching pin A.
  - Logger no longer blocks forever in setup() waiting for a USB serial
    monitor that may never attach.

	
## Commit 10

  - Fixed a boot-loop crash (Guru Meditation Error: LoadProhibited) in
    BleHidKeyboard::begin(). The single-argument hid->manufacturer(name)
    setter dereferences a BLEHIDDevice member that the ESP32 core's own
    BLEHIDDevice constructor never initializes; only the no-argument
    hid->manufacturer() getter actually creates that characteristic.
    Fixed by calling the getter first: hid->manufacturer()->setValue(name).

## Commit 11 (v0.3.0)

- WiFi config portal: access point "SDR Maestro" (password `aaaaaaaa`),
  web page at http://192.168.4.1/ to edit each encoder's 4 events per
  profile and switch the active profile, without re-flashing.
- Multi-profile support and boot-time profile selection.
- The config AP turns itself off 5 minutes after boot (waits while a
  client is still connected).
- Bindings are saved in NVS (Preferences).

## Commit 12 (v0.4.0)

- Web page: Turn Left column now comes before Turn Right.
- Brackets, braces and the whole US punctuation block added
  (`LEFT_BRACKET` `[`, `RIGHT_BRACKET` `]`, `LEFT_BRACE` `{`,
  `RIGHT_BRACE` `}`, `LESS_THAN`, `GREATER_THAN`, ...). `CHAR:` handles
  every printable ASCII character and adds Shift automatically.
- USB HID (TinyUSB) with automatic switching: USB while a host is
  attached, BLE otherwise. Compiles out in "Hardware CDC and JTAG" mode.
- 7 profiles: OpenWebRX, SDRuno, SDRangel, SDR++, SDR Console, HDSDR,
  CubicSDR (`DefaultProfiles.cpp` replaces `OpenWebRXProfile.cpp`).
- "Reset to defaults" button per profile.
- Piezo buzzer on GPIO21 and RGB status LED on GPIO48.

## Commit 12a (v0.4.1)

- Renamed `UsbHidKeyboard.h/.cpp` to `UsbHidTransport.h/.cpp`: on Windows
  the sketch's own file shadowed the core's `USBHIDKeyboard.h`
  (case-insensitive file system), breaking USB-OTG builds.
- Repository cleanup: all sketch files moved into the `SDR_Maestro/`
  folder so Arduino IDE can open it directly; `README.md`, `CHANGELOG.md`,
  `LICENSE` and `CLAUDE.md` stay in the repository root.

## Commit 13 (v0.5.0)

### Fixed
- **Windows 10/11 over BLE: paired but sent no keystrokes.** The ESP32 core
  starts its BLE stack with bonding switched off (`sm_bonding = 0`);
  Windows needs a bonded, encrypted link before it accepts HID reports.
  Now: bonding + Secure Connections, "Just Works" (no PIN), plus the
  standard keyboard LED output report. Re-pair once after flashing.
- Web page values are HTML-escaped (`CHAR:'` used to break the form).

### Added
- Mouse over BLE and USB: `MOUSE:LEFT RIGHT MIDDLE BACK FORWARD`,
  `MOUSE:WHEEL_UP WHEEL_DOWN WHEEL_LEFT WHEEL_RIGHT`.
- Combos and sequences: `+` = pressed together (modifiers, up to 3 keys,
  mouse buttons, wheel), `,` = one after the other (up to 4 steps per
  binding), `DELAY:ms`.
- 8 named macros (up to 8 steps each), new Macros page, `MACRO:n` on any
  encoder event of any profile.
- Turn speed per encoder and profile: presses per click (×1–×20), clicks
  per press (1–10), acceleration; "copy to all profiles".
- Battery monitor on GPIO1 (2 × 100 kΩ): BLE Battery Service level,
  USB battery report, warnings at 50 % and 15 % (Bluetooth update + beeps),
  shown on the web page.
- Settings page (stored in flash): buzzer on/off, frequency, volume, test
  beep; debug click on every turn/press (default volume 50 %); battery
  on/off, divider calibration, warning levels, warning beep; encoder steps
  per click; long-press time; key hold time; USB auto-switch; AP timeout
  (0 = never); LED brightness; factory reset.
- "Key map – HELP" page: all key, character, media, mouse and modifier
  names with HID codes, syntax and examples, keyboard-layout note.
- More key names: F13–F24, numeric keypad, `MENU`, `NUM_LOCK`, `QUOTE`,
  letters/digits as `KEY:A` / `KEY:7`, bare names (`TAB` = `KEY:TAB`) and
  aliases (`UP`, `PGUP`, `ESCAPE`, `WIN`, …). More media keys (16-bit
  usages: brightness, calculator, browser keys, …).

### Changed
- Buzzer default frequency 4000 → **1880 Hz** (LC tank resonance); PWM
  volume control instead of `tone()`.
- Encoders decoded in a pin-change interrupt — no lost clicks while a long
  macro is being sent.
- USB HID: one custom report descriptor (keyboard + media + mouse +
  battery) instead of the core's `USBHIDKeyboard` / `USBHIDConsumerControl`.
- Storage: one flash blob per profile (bindings + turn speed), plus
  `macros` and `settings`. Bindings saved by v0.3/v0.4 are converted
  automatically.
- `HidKey` / `HidMediaKey` moved from `BleHidKeyboard.h` to `HidCodes.h`.
- Partition scheme recommendation: "Huge APP (3MB No OTA/1MB SPIFFS)"
  (core 3.3.13 has no "Maximum APP" for ESP32S3 Dev Module).
