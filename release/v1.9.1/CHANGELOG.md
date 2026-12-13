## Download Instructions

**Make sure you download the correct version for your screen size!**

| Use Case | File to Download |
|----------|------------------|
| **New device** (first time flashing) | `firmware-v1.9.1-OLED_0.96inch.bin`, `firmware-v1.9.1-OLED_1.3inch.bin` or `firmware-v1.9.1-OLED_1.54inch.bin` |
| **Existing device** (OTA update via web interface) | `OTA_ONLY_firmware-v1.9.1-OLED_0.96inch.bin`, `OTA_ONLY_firmware-v1.9.1-OLED_1.3inch.bin` or `OTA_ONLY_firmware-v1.9.1-OLED_1.54inch.bin` |
| **New ESP32-S3 device** | `firmware-v1.9.1-ESP32-S3-OLED_0.96inch.bin`, `firmware-v1.9.1-ESP32-S3-OLED_1.3inch.bin` or `firmware-v1.9.1-ESP32-S3-OLED_1.54inch.bin` |
| **Existing ESP32-S3 device** | `OTA_ONLY_firmware-v1.9.1-ESP32-S3-OLED_0.96inch.bin`, `OTA_ONLY_firmware-v1.9.1-ESP32-S3-OLED_1.3inch.bin` or `OTA_ONLY_firmware-v1.9.1-ESP32-S3-OLED_1.54inch.bin` |

> 0.96" SSD1306 and 2.42" SSD1309 share the `0.96inch` image. 1.3" SH1106 and 1.54" CH1116 each have their own image - do not mix them up. ESP32-S3 boards (SuperMini or any S3 with 4MB+ flash) take the `ESP32-S3` images only; the wiring is the same as on the C3.

## PC companion app

No changes since v1.7.0. `pc_stats_monitor_v4.exe` is attached to this release as well. Linux users run it from source: [`PC-Companion-App-v4/linux-companion/`](https://github.com/Keralots/SmallOLED-PCMonitor/tree/main/PC-Companion-App-v4/linux-companion).

You can also flash directly from your browser (no tools to install): https://smalloled.stolaris.dev/

> **Older devices need one USB re-flash.** Devices still on the original partition layout (first flashed before v1.5.1 and only updated over the air since) cannot take this build over OTA. Export your config, re-flash once with the browser flasher, then import the backup.


# v1.9.1 - Changelog

## Changes

- **Holding the touch button now dims or brightens the LED in turns.** Before, a hold always dimmed the LED while it was on, so if you dimmed too far you had to switch it off and start again. Now each hold goes the other way from the previous one: let go and hold again to correct an overshoot. When the LED is off, a hold still ramps it up, and at full brightness it ramps down.

## Fixes

- **A tap took about a second to change the clock.** Waiting for a possible triple tap, saving the settings and waiting for the next frame added up. A tap now switches the clock style or screen at once, and the chosen style is saved 2 seconds after the last tap.
- **Light or quick taps were sometimes ignored.** Short touches, especially while an animation was busy, could be missed. The button is now read from an interrupt, so every tap counts and press lengths are measured exactly.
- **Animations stuttered every 30 seconds until the clock synced.** While the device was still waiting for the network time, it paused for a moment every 30 seconds. It no longer does.
