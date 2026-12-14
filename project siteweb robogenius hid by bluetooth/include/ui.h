#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include "config.h"
#include "settings.h"
#include "hid_controller.h"
#include "web_remote.h"

extern TFT_eSPI tft;

enum ScreenState {
  SCREEN_MAIN,
  SCREEN_KEYBOARD,
  SCREEN_WIFI_PORTAL,
  SCREEN_SETTINGS
};

enum TargetField {
  FIELD_URL,
  FIELD_BLE_NAME
};

struct Button {
  int x, y, w, h;
  String label;
  uint16_t bgColor;
  uint16_t textColor;
  uint16_t borderColor;
  uint8_t textSize;
  bool isVisible;

  Button() : x(0), y(0), w(0), h(0), label(""), bgColor(COLOR_BTN_BG), textColor(COLOR_TEXT_LIGHT), borderColor(COLOR_BTN_BORDER), textSize(1), isVisible(true) {}
  Button(int _x, int _y, int _w, int _h, const String& _label, uint16_t _bg = COLOR_BTN_BG, uint16_t _fg = COLOR_TEXT_LIGHT, uint16_t _border = COLOR_BTN_BORDER, uint8_t _size = 1)
    : x(_x), y(_y), w(_w), h(_h), label(_label), bgColor(_bg), textColor(_fg), borderColor(_border), textSize(_size), isVisible(true) {}

  void draw(TFT_eSPI& tft, bool pressed = false) const;
  bool contains(int tx, int ty) const;
};

class UIManager {
public:
  UIManager(TFT_eSPI& display);
  void begin();
  void setBleConnected(bool connected);
  void handleTouch(int tx, int ty);

  void showMainScreen();
  void showKeyboardScreen(TargetField field);
  void showWifiPortalScreen();
  void showSettingsScreen();

  void showNotification(const String& msg, uint16_t color = COLOR_SUCCESS);

private:
  TFT_eSPI& _tft;
  ScreenState _currentState;
  bool _bleConnected;
  TargetField _editField;

  String _keyboardBuffer;
  bool _kbShift;
  bool _kbSymbols;

  void renderMainScreen();
  void renderKeyboardScreen();
  void renderWifiPortalScreen();
  void renderSettingsScreen();

  void handleMainTouch(int x, int y);
  void handleKeyboardTouch(int x, int y);
  void handleWifiPortalTouch(int x, int y);
  void handleSettingsTouch(int x, int y);

  void drawLogo(int x, int y, int size);
};

extern UIManager ui;

