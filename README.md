# ESP32-S3 Retro Terminal (AMOLED, LVGL)

**A tiny green-screen control terminal for a diorama:** boot sequence, menus, live status of lights, door and radio, local sensors and a real-time clock, on a 1.8" AMOLED touch display.

▶️ **See it working:** [watch the build videos on YouTube](https://www.youtube.com/@RedRocket_ArtStudio/videos)
<!-- Add a GIF or photo here: ![demo](docs/demo.gif) -->

Part of the living diorama series on [RedRocket_Art Studio](https://www.youtube.com/@RedRocket_ArtStudio).

## What it does
- 🖥️ **Retro terminal UI on LVGL**: integrity check, boot splash, main menu, status screens, settings (brightness, font color, date/time)
- 📡 **ESP-NOW link** to the diorama modules: light modes, door control, radio control
- 🌡️ **Local sensors**: AHT21 temperature/humidity + ENS160 air quality
- 🕰️ **PCF85063 RTC** with coin-cell backup, settings saved in NVS
- 🔋 Battery / charging status in the footer
- 🔊 UI sounds via the on-board ES8311 codec
- Demo mode: runs without the other modules

## Hardware
- **Waveshare ESP32-S3 Touch AMOLED 1.8"**
- AHT21 + ENS160 sensor board (I2C on GPIO41/42)
- 2 buttons (GPIO17/18), desk lamp LED (GPIO40)
- CR2032 for the RTC

## Build
1. Arduino IDE, board **ESP32S3 Dev Module** (settings for the Waveshare board)
2. Libraries: LVGL (config in `lv_conf.h`), Adafruit XCA9554
3. Pins and options: `pin_config.h`
4. Open `Fallout_terminal_Gen2.ino`, flash

## Works together with
- [Audio Server](https://github.com/RedRocketArtStudio/ESP32-Diorama-Audio-Server)
- [Lamps & Door Module](https://github.com/RedRocketArtStudio/ESP32-Diorama-Lights-and-Door)

## 📘 Want to build the whole thing?
The **full step-by-step build guide** is on Patreon, **chapter 1 is free**:
👉 https://www.patreon.com/RedRocket_ArtStudio

## License
Code: MIT. Font: Share Tech (SIL Open Font License). Inspired by retro-futuristic wasteland games; not affiliated with or endorsed by any game publisher.
