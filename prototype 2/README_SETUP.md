# CYD ESP32 Hardware Password Manager & Hardware Diagnostic Suite
Target Hardware: ESP32-2432S028R (Cheap Yellow Display / 2.8" ILI9341 320x240 + XPT2046 Resistive Touch)

## Included Projects:

### 1. 01_CYD_Screen_Touch_Tester
- Lightweight, self-contained diagnostic sketch.
- Fixes the 80px static band by properly driving the full 320x240 resolution.
- Draws red, green, and cyan borders right to the outer edges.
- Sets up XPT2046 on dedicated HSPI (`CLK:25, MISO:39, MOSI:32, CS:33, IRQ:36`).
- Real-time crosshair drawing, coordinate display, and interactive buttons.

### 2. 02_CYD_Password_Manager_Fixed
- Full multi-screen Hardware Password Manager.
- Resolved SPI collision between TFT_eSPI (VSPI) and Touch (HSPI).
- Removed conflicting `-D TOUCH_CS=33` from TFT_eSPI build flags.
- Calibrated touch coordinate mapping in landscape orientation.
- LittleFS local storage for vault items.
- BLE Keyboard auto-typing emulation.
