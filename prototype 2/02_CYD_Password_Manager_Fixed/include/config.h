#pragma once
#include <Arduino.h>

// ==================== HARDWARE CONFIGURATION (CYD ESP32-2432S028R) ====================
// Display Backlight Pin
#define TFT_BL_PIN 21

// Touch Screen SPI Pins (Dedicated HSPI bus on standard CYD)
#define XPT2046_IRQ  36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK  25
#define XPT2046_CS   33

// Touch Calibration (Landscape mode)
#define TOUCH_X_MIN 200
#define TOUCH_X_MAX 3800
#define TOUCH_Y_MIN 240
#define TOUCH_Y_MAX 3800

// Screen Dimensions
#define SCREEN_WIDTH  320
#define SCREEN_HEIGHT 240
#define SCREEN_ROTATION 1

// Security Configuration
#define DEFAULT_MASTER_PIN "1234"
#define BLE_DEVICE_NAME    "CYD Vault"

// Keyboard Layout (Auto-Type mapping)
enum KeyboardLayout {
  LAYOUT_QWERTY = 0,
  LAYOUT_AZERTY = 1
};

// ==================== COLOR PALETTE (RGB565) ====================
#define COLOR_BG          0x0842
#define COLOR_HEADER      0x1084
#define COLOR_CARD        0x18C5
#define COLOR_CARD_BORDER 0x2967
#define COLOR_PRIMARY     0x04FF
#define COLOR_SUCCESS     0x064A
#define COLOR_DANGER      0xF9A6
#define COLOR_WARNING     0xFD20
#define COLOR_TEXT_LIGHT  0xFFFF
#define COLOR_TEXT_MUTED  0x9CD3
#define COLOR_BTN_BG      0x2126
#define COLOR_BTN_BORDER  0x4A6B
