#pragma once
#include <Arduino.h>

// ==================== CYD HARDWARE CONFIGURATION ====================
#define TFT_BL_PIN 21

// Touch Screen SPI Pins (Dedicated HSPI bus)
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

// Defaults
#define DEFAULT_BLE_NAME   "CYD Remote HID"
#define DEFAULT_WIFI_SSID  "CYD-Control"
#define DEFAULT_WIFI_PASS  "12345678"
#define DEFAULT_LAUNCH_URL "https://www.youtube.com"

// Keyboard Layout
enum KeyboardLayout {
  LAYOUT_QWERTY = 0,
  LAYOUT_AZERTY = 1
};

// ==================== COLOR PALETTE (RGB565) ====================
#define COLOR_BG          0x0842 // Deep charcoal
#define COLOR_HEADER      0x1084
#define COLOR_CARD        0x18C5
#define COLOR_CARD_BORDER 0x2967
#define COLOR_PRIMARY     0x07FF // Cyan
#define COLOR_SUCCESS     0x07E0 // Bright Emerald Green
#define COLOR_DANGER      0xF9A6 // Coral Red
#define COLOR_WARNING     0xFD20 // Orange
#define COLOR_TEXT_LIGHT  0xFFFF // White
#define COLOR_TEXT_MUTED  0x9CD3 // Slate Gray
#define COLOR_BTN_BG      0x2126
#define COLOR_BTN_BORDER  0x4A6B

