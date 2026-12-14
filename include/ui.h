#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include "config.h"
#include "vault.h"

extern TFT_eSPI tft;

enum ScreenState {
  SCREEN_WELCOME,
  SCREEN_PIN_ENTRY,
  SCREEN_VAULT,
  SCREEN_ADD_CREDENTIAL,
  SCREEN_KEYBOARD_MODAL,
  SCREEN_PHONE_SYNC
};

enum InputTargetField {
  FIELD_LABEL,
  FIELD_USERNAME,
  FIELD_PASSWORD,
  FIELD_URL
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

  void showWelcomeScreen();
  void showPinEntryScreen();
  void showVaultScreen(int page = 0);
  void showAddCredentialScreen(int editIndex = -1);
  void showKeyboardModal(InputTargetField targetField);

  void showPhoneSyncScreen();

  void handleTouch(int tx, int ty);

  ScreenState getCurrentState() const { return _currentState; }
  void flashError(const String& message);
  void showNotification(const String& message, uint16_t color = COLOR_SUCCESS);

  typedef void (*PasteCallback)(const String& user, const String& pass);
  typedef void (*SingleTypeCallback)(const String& text, bool pressEnter);
  typedef void (*OpenBrowserCallback)(const String& url);
  typedef void (*PcCopyCallback)(const String& targetField);

  void setPasteCallback(PasteCallback cb) { _pasteCallback = cb; }
  void setSingleTypeCallback(SingleTypeCallback cb) { _singleTypeCallback = cb; }
  void setOpenBrowserCallback(OpenBrowserCallback cb) { _openBrowserCallback = cb; }
  void setPcCopyCallback(PcCopyCallback cb) { _pcCopyCallback = cb; }

  void receiveClipboardData(const String& field, const String& data);

private:
  TFT_eSPI& _tft;
  ScreenState _currentState;
  bool _bleConnected;

  void drawStaticLogo(int x = 280, int y = 4, int size = 32);

  String _enteredPin;
  int _pinAttempts;

  int _currentVaultPage;
  const int ITEMS_PER_PAGE = 3;

  int _editingIndex;
  String _inputLabel;
  String _inputUser;
  String _inputPass;
  String _inputUrl;
  bool _showPassword;
  bool _waitingSerialClipboard;
  InputTargetField _activeField;

  String _keyboardBuffer;
  bool _kbShift;
  bool _kbSymbols;

  PasteCallback _pasteCallback;
  SingleTypeCallback _singleTypeCallback;
  OpenBrowserCallback _openBrowserCallback;
  PcCopyCallback _pcCopyCallback;

  void renderWelcomeScreen();
  void renderPinEntryScreen();
  void renderPinDisplay();
  void renderVaultScreen();
  void renderAddCredentialScreen();
  void renderKeyboardModal();
  void renderPhoneSyncScreen();

  void handleWelcomeTouch(int x, int y);
  void handlePinEntryTouch(int x, int y);
  void handleVaultTouch(int x, int y);
  void handleAddCredentialTouch(int x, int y);
  void handleKeyboardTouch(int x, int y);
  void handlePhoneSyncTouch(int x, int y);
};

extern UIManager ui;
