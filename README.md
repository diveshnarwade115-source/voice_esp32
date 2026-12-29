# voice_esp32

<<<<<<< HEAD
# Voice ESP32 — Standalone Offline Voice Control

Standalone, computer-free voice-controlled 8-channel relay system built on an **ESP32-S3 (N16R8)** with an **INMP441** I2S microphone and I2S audio output. It uses Espressif's `ESP_SR` speech recognition engine with the wake word **"Hi ESP"** and optional pre-recorded voice clips (`clips.h`).

## Features

- **100% offline voice control**: Wake word detection (**"Hi ESP"**) and multi-command recognition run locally via `ESP_SR`.
- **8-channel relay control**: Supports individual outputs and group/all-on/all-off commands (configured as active-low `OUTPUT_OPEN_DRAIN` by default).
- **DC-offset removal & gain boost**: `LoudMic` wraps `I2SClass` to track/remove DC offset and scale input samples by `MIC_GAIN` before recognition.
- **Audio feedback**: Plays matching clips from `clips.h` (when present) or falls back to a 1 kHz confirmation beep.
- **Serial diagnostics**: Logs status messages and 1-second peak microphone levels (`Mic level`) at `115200` baud.

## Hardware & Pinout

| Subsystem | Component | ESP32-S3 GPIO | Notes |
| :--- | :--- | :--- | :--- |
| **Microphone (I2S RX)** | INMP441 | SCK: `5`, WS: `4`, SD: `6` | Mono, 16 kHz, 32-bit RX transformed to 16-bit |
| **Amplifier (I2S TX)** | I2S DAC/Amp | BCLK: `15`, LRC: `16`, DIN: `7` | Mono, `VOLUME_SHIFT = 2` (`0` = loudest) |
| **Relay IN1** | Light 1 | `8` | `key: light1`, active-low |
| **Relay IN2** | Light 2 | `9` | `key: light2`, active-low |
| **Relay IN3** | Fan 1 | `10` | `key: fan1`, active-low |
| **Relay IN4** | Fan 2 | `11` | `key: fan2`, active-low |
| **Relay IN5** | Tube light | `12` | `key: tube`, active-low |
| **Relay IN6** | Socket 1 | `13` | `key: socket1`, active-low |
| **Relay IN7** | Socket 2 | `14` | `key: socket2`, active-low |
| **Relay IN8** | Spare output | `17` | `key: spare`, active-low |

## Project Files

- `voice_esp32.ino` — Main sketch: I2S mic/amp setup, `ESP_SR` callbacks, relay control, and Serial monitoring.
- `commands.h` — Declares `Command` and `parseCommand(const char *text)` used by `execute()`.
- `clips.h` *(optional)* — Defines `Clip` and `CLIPS[]` for spoken responses (`sorry`, `<key>_on`/`<key>_off`, `lights_on`, `fans_on`, `sockets_on`, `all_on`, etc.).

## Arduino IDE Setup

1. Install **esp32 by Espressif Systems** core **3.3 or newer** in Boards Manager.
2. Select **ESP32S3 Dev Module** (matching the N16R8 hardware—ensure PSRAM and a compatible partition scheme are enabled for `ESP_SR`).
3. Ensure `commands.h` (and optionally `clips.h`) are in the sketch folder.
4. Open Serial Monitor at **115200 baud**, compile, and upload.

## Usage & Voice Commands

1. Power on; wait for the startup beep and `READY. Say "Hi ESP".`
2. Say **"Hi ESP"** and wait for the confirmation beep (`Yes? Say a command.`).
3. Speak one of the configured commands:
   - **Individual**: `turn on/off light one`, `turn on/off light two`, `turn on/off fan one`, `turn on/off fan two`, `turn on/off tube light`, `turn on/off socket one`, `turn on/off socket two`, `turn on/off spare`
   - **Shorthand / Groups**: `turn on/off light`, `turn on/off all lights`, `turn on/off all fans`, `turn on/off all sockets`, `turn on/off everything`
4. On timeout, the sketch either says *"Sorry, I didn't understand."* (if no command was heard) or double-beeps before returning to wake-word mode.

## Tuning

- **`MIC_GAIN`**: Default `4`; raise (e.g., to `16`) if `Mic level` in Serial Monitor stays low.
- **`VOLUME_SHIFT`**: Default `2`; lower toward `0` for louder speaker playback.
- **`ACTIVE_LOW`**: Default `true`; set to `false` if your relay board switches on `HIGH`.
=======
this is my esp project
-Divesh
>>>>>>> ffc53c0ec86ce6bb3266e41b3c4f75f56c3de4ac
