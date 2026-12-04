//=============================================================================
// File: Version.h
// Commit: 12
// Version: 0.4.0
//=============================================================================

#ifndef VERSION_H
#define VERSION_H

#define PROJECT_NAME        "SDR Maestro"
#define PROJECT_VERSION     "0.4.0"
#define PROJECT_COMMIT      "Commit 12"

// Commit 12 changes:
//  - Web config page: the per-encoder table now lists Turn Left before
//    Turn Right (columns 2 and 3 swapped, header and input field together
//    - the saved field names are unchanged, so nothing about stored
//    bindings moved). See EVENT_COLUMNS in WebConfigServer.cpp.
//  - Added the bracket / brace / angle-bracket keys, plus the rest of the
//    US-layout punctuation block, to both HidKey and the web page's key
//    names: LEFT_BRACKET [ RIGHT_BRACKET ] LEFT_BRACE { RIGHT_BRACE }
//    LESS_THAN < GREATER_THAN > COMMA PERIOD SLASH BACKSLASH SEMICOLON
//    APOSTROPHE GRAVE PLUS UNDERSCORE COLON QUESTION PIPE TILDE.
//    PAGE_UP / PAGE_DOWN were already present and are now also bound by
//    default on encoder 4. CHAR: now handles every printable ASCII
//    character (CHAR:{ , CHAR:> and so on), adding SHIFT automatically.
//    The web page carries a full key-name reference at the bottom.
//  - Added USB HID with automatic transport switching: while a USB host
//    is attached, key presses go out over the native USB port; unplug the
//    cable and they fall back to BLE with no re-pairing. Requires
//    Tools > USB Mode = "USB-OTG (TinyUSB)"; compiles out cleanly in
//    Hardware-CDC mode. See UsbHidTransport.h and HIDManager.cpp.
//  - Profiles expanded from 5 to 7, one per supported SDR program:
//    0 OpenWebRX, 1 SDRuno, 2 SDRangel, 3 SDR++, 4 SDR Console,
//    5 HDSDR, 6 CubicSDR. Profile count is no longer tied to encoder
//    count. Boot-time pick is now: short-press encoder N -> profile N,
//    long-press encoder N -> profile N+5. See DefaultProfiles.cpp.
//  - Added a "Reset to defaults" button per profile on the web page,
//    backed by StorageManager::clearProfile().
//  - Added piezo buzzer feedback on GPIO21 at 4 kHz (Buzzer.h/.cpp,
//    non-blocking): N short beeps for profile N-1 at boot, 2 long beeps
//    when a BLE host connects, 1 long beep when the config AP shuts down.
//  - Added built-in RGB LED status on GPIO48 (StatusLed.h/.cpp), highest
//    priority first: red blinking = USB HID host attached; blue steady =
//    BLE connected; green steady = client on the config AP; green
//    blinking = AP up and waiting; blue blinking = AP off, BLE
//    advertising.
//  - OpenWebRXProfile.h/.cpp replaced by DefaultProfiles.h/.cpp.
//
// Commit 12a fix:
//  - Renamed UsbHidKeyboard.h/.cpp to UsbHidTransport.h/.cpp. On Windows
//    the sketch folder is on the include path and filenames are matched
//    case-insensitively, so "UsbHidKeyboard.h" was being picked up to
//    satisfy the core's own #include <USBHIDKeyboard.h>. Its include
//    guard had already fired, so that include expanded to nothing and
//    USBHIDKeyboard was never declared - producing
//    "error: 'USBHIDKeyboard' does not name a type" in USB-OTG builds.
//
// Commit 11 changes:
//  - Added a WiFi config portal: the device runs a small access point
//    (AP_SSID/AP_PASSWORD in Config.h) with a web page for defining what
//    each encoder's 4 events send, per profile, and for switching the
//    active profile - all without re-flashing the sketch. See
//    WebConfigServer.h/.cpp and ActionCodec.h/.cpp.
//  - Added multi-profile support and boot-time profile selection.
//  - The config AP shuts itself off AP_TIMEOUT_MS (default 5 min) after
//    boot, provided nobody is connected to it at that point.
//  - StorageManager now persists each profile's customizations via the
//    ESP32 core's bundled Preferences/NVS library.
//
// Commit 10 changes:
//  - Fixed a boot-loop crash (Guru Meditation Error: LoadProhibited) in
//    BleHidKeyboard::begin(). The single-argument hid->manufacturer(name)
//    setter dereferences a BLEHIDDevice member that the ESP32 core's own
//    BLEHIDDevice constructor never initializes; only the no-argument
//    hid->manufacturer() getter actually creates that characteristic.
//    Fixed by calling the getter first: hid->manufacturer()->setValue(name).
//
// Commit 9 changes:
//  - Removed the dependency on the external "ESP32 BLE Keyboard" library
//    (unmaintained, doesn't compile on ESP32 core 3.x). BLE HID keyboard +
//    media-key support is now implemented directly on top of the BLE
//    classes bundled with ESP32 Arduino core 3.x itself.
//  - Reworked the action/profile pipeline so each encoder event maps
//    directly to a KeyAction.
//  - Fixed ButtonManager double-firing both the short-press AND the
//    long-press action on every long hold.
//  - Reworked EncoderManager to decode both quadrature pins with a
//    transition table instead of only watching pin A.
//  - Logger no longer blocks forever in setup() waiting for a USB serial
//    monitor that may never attach.

#define PROJECT_BUILD_DATE  __DATE__
#define PROJECT_BUILD_TIME  __TIME__

#endif
