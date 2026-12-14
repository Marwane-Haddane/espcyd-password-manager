# CYD ESP32 Hardware Password Manager

A complete, touch-enabled Hardware Password Manager built for the **ESP32 Cheap Yellow Display (CYD / ESP32-2432S028R)**.

---

## Install Prebuilt Firmware (No IDE Needed)

Download the firmware binaries from the [latest release](https://github.com/Marwane-Haddane/espcyd-password-manager/releases/latest) (or from [`docs/firmware/`](docs/firmware/)).

### Option 1 — Command Line (`esptool`, Recommended)

Flash the single merged image at `0x0`:

```bash
pip install esptool
esptool --chip esp32 --baud 460800 write-flash 0x0 espcyd-password-manager-v1.0.0-merged.bin
```

Or flash the separate parts:
- `bootloader.bin` at `0x1000`
- `partitions.bin` at `0x8000`
- `boot_app0.bin` at `0xe000`
- `firmware.bin` at `0x10000`

### Option 2 — Browser Web Installer (`docs/`)

1. Serve [`docs/`](docs/) locally (`python -m http.server 8000` inside `docs/`) or host via GitHub Pages.
2. Open `http://localhost:8000` in **Chrome** or **Edge**, plug the CYD in with a USB data cable, and click **Install on my CYD**.

### Firmware Files

| File | Flash at | Use |
| :--- | :--- | :--- |
| `espcyd-password-manager-v1.0.0-merged.bin` | `0x0` | Complete all-in-one flash image (recommended) |
| `bootloader.bin` | `0x1000` | Second-stage bootloader |
| `partitions.bin` | `0x8000` | Partition table (`min_spiffs.csv`) |
| `boot_app0.bin` | `0xe000` | OTA boot data partition |
| `firmware.bin` | `0x10000` | Password Manager application |
| `SHA256SUMS.txt` | — | SHA-256 verification checksums |

---

## Features

- **Static Top-Right Logo**: Renders your custom RGB565 logo (from `include/logo.h`) scaled to a crisp ~34x34 px footprint on **every screen**.
- **Touch-Optimized UI**:
  - **Screen 1 (Welcome)**: "WELCOME" banner with subtext and `[ LET'S START ]` button.
  - **Screen 2 (Master PIN Lock)**: Masked PIN field, 3x4 numeric keypad (0-9, CLR, OK), wrong PIN error flash. (Default PIN: `1234`).
  - **Screen 3 (Vault Dashboard)**: Paginated credential list, live BLE connection status, quick `[ PASTE ]` auto-type buttons, and `[ + ADD NEW ]`.
  - **Screen 4 (Add / Edit Form)**: Form with Label, Username, Password, `[ COPY PC ]` Serial clipboard sync, Show/Hide password toggle, and Save to LittleFS.
  - **Screen 5 (On-Screen Keyboard)**: Full QWERTY + Numbers/Symbols touch keyboard for direct on-device typing.
- **Auto-Type HID Emulation**:
  - **BLE Keyboard**: Pairs wirelessly with your PC, Mac, or phone as `"CYD Vault"` (supports QWERTY and French AZERTY layouts). Tapping `[ PASTE ]` types `Username` → `TAB` → `Password` → `ENTER`.
  - **Serial Output**: Simultaneously sends credentials over USB Serial (115200 baud).
- **Local Wi-Fi Web Portal**:
  - Access Point `CYD-Vault` (password `cydvault1234`) serving a mobile-friendly web UI to view, copy, add, and delete credentials protected by your Master PIN.
- **Persistent Storage**:
  - Uses `LittleFS` storing `/vault.json` in internal ESP32 flash memory.
- **Python PC Companion Tool**:
  - `tools/pc_companion.py` captures PC clipboard and syncs it with the CYD when `[ COPY PC ]` is tapped.

---

## Hardware Configuration (CYD)

| Component | Pin / Setting |
| :--- | :--- |
| **Board** | ESP32-2432S028R (4 MB flash, DIO, 40 MHz) |
| **Display** | 2.8" 320x240 TFT (`ST7789_DRIVER`, Landscape, Rotation 1) |
| **Display SPI (VSPI)** | MOSI `13`, MISO `12`, SCLK `14`, CS `15`, DC `2`, RST `-1` |
| **Display Backlight** | GPIO `21` |
| **Touch Controller** | XPT2046 Resistive (dedicated HSPI) |
| **Touch CS / IRQ** | CS `33`, IRQ `36` |
| **Touch SPI (HSPI)** | CLK `25`, MISO `39`, MOSI `32` |

---

## Build from Source & Usage

### 1. Build & Flash with PlatformIO
Open the project in **PlatformIO** (VS Code) or run:
```bash
pio run --target upload
```

### 2. Connect via Bluetooth (Wireless Auto-Type)
1. On your PC/Laptop, open **Bluetooth Settings** -> **Add Device**.
2. Select **"CYD Vault"**.
3. Once paired, the badge on the CYD screen turns green (`BLE: ON`), and pressing `[ PASTE ]` types into your active window.

### 3. Run PC Companion (Optional Clipboard Sync)
```bash
pip install pyserial pyperclip
python tools/pc_companion.py
```
When you tap `[ COPY PC ]` on the CYD while adding an entry, the companion tool sends your PC's clipboard text to the device.
