#include "hid_controller.h"

HIDController hidController;

#define MOD_NONE        0x00
#define MOD_LSHIFT      0x02
#define MOD_RALT_ALTGR  0x40

HIDController::HIDController() : _bleKeyboard(nullptr), _initialized(false) {}

void HIDController::begin(const String& deviceName) {
  if (_bleKeyboard) {
    delete _bleKeyboard;
  }
  _bleKeyboard = new BleKeyboard(deviceName.c_str(), "CYD Security Lab", 100);
  _bleKeyboard->begin();
  _bleKeyboard->setDelay(15);
  _initialized = true;
  Serial.println("[HID] BLE Keyboard started as: " + deviceName);
}

bool HIDController::isConnected() const {
  if (!_bleKeyboard) return false;
  return _bleKeyboard->isConnected();
}

void HIDController::restartBLE(const String& newName) {
  Serial.println("[HID] Restarting BLE with new name: " + newName);
  if (_bleKeyboard) {
    _bleKeyboard->end();
    delete _bleKeyboard;
    _bleKeyboard = nullptr;
  }
  delay(300);
  begin(newName);
}

void HIDController::sendRawKey(uint8_t keycode, uint8_t modifiers) {
  if (!_bleKeyboard || !_bleKeyboard->isConnected()) return;
  KeyReport report = {0};
  report.modifiers = modifiers;
  report.keys[0] = keycode;
  _bleKeyboard->sendReport(&report);
  delay(12);
  memset(&report, 0, sizeof(KeyReport));
  _bleKeyboard->sendReport(&report);
  delay(12);
}

void HIDController::sendCharAZERTY(char c) {
  if (!_bleKeyboard) return;

  // Lowercase a-z
  if (c >= 'a' && c <= 'z') {
    switch (c) {
      case 'a': sendRawKey(0x14, MOD_NONE); return;
      case 'm': sendRawKey(0x33, MOD_NONE); return;
      case 'q': sendRawKey(0x04, MOD_NONE); return;
      case 'w': sendRawKey(0x1D, MOD_NONE); return;
      case 'z': sendRawKey(0x1A, MOD_NONE); return;
      default:
        sendRawKey(0x04 + (c - 'a'), MOD_NONE);
        return;
    }
  }

  // Uppercase A-Z
  if (c >= 'A' && c <= 'Z') {
    switch (c) {
      case 'A': sendRawKey(0x14, MOD_LSHIFT); return;
      case 'M': sendRawKey(0x33, MOD_LSHIFT); return;
      case 'Q': sendRawKey(0x04, MOD_LSHIFT); return;
      case 'W': sendRawKey(0x1D, MOD_LSHIFT); return;
      case 'Z': sendRawKey(0x1A, MOD_LSHIFT); return;
      default:
        sendRawKey(0x04 + (c - 'A'), MOD_LSHIFT);
        return;
    }
  }

  // Digits 0-9
  if (c >= '1' && c <= '9') {
    sendRawKey(0x1E + (c - '1'), MOD_LSHIFT);
    return;
  }
  if (c == '0') {
    sendRawKey(0x27, MOD_LSHIFT);
    return;
  }

  // Punctuation and Symbols
  switch (c) {
    case ' ':  sendRawKey(0x2C, MOD_NONE); return;
    case '@':  sendRawKey(0x27, MOD_RALT_ALTGR); return;
    case '.':  sendRawKey(0x36, MOD_LSHIFT); return;
    case ',':  sendRawKey(0x10, MOD_NONE); return;
    case ';':  sendRawKey(0x36, MOD_NONE); return;
    case ':':  sendRawKey(0x37, MOD_NONE); return;
    case '/':  sendRawKey(0x37, MOD_LSHIFT); return;
    case '!':  sendRawKey(0x38, MOD_NONE); return;
    case '?':  sendRawKey(0x10, MOD_LSHIFT); return;
    case '-':  sendRawKey(0x23, MOD_NONE); return;
    case '_':  sendRawKey(0x25, MOD_NONE); return;
    case '+':  sendRawKey(0x2E, MOD_LSHIFT); return;
    case '=':  sendRawKey(0x2E, MOD_NONE); return;
    case '*':  sendRawKey(0x55, MOD_NONE); return;
    case '#':  sendRawKey(0x20, MOD_RALT_ALTGR); return;
    case '&':  sendRawKey(0x1E, MOD_NONE); return;
    case '\"': sendRawKey(0x20, MOD_NONE); return;
    case '\'': sendRawKey(0x21, MOD_NONE); return;
    case '(':  sendRawKey(0x22, MOD_NONE); return;
    case ')':  sendRawKey(0x2D, MOD_NONE); return;
    case '$':  sendRawKey(0x30, MOD_NONE); return;
    case '%':  sendRawKey(0x34, MOD_LSHIFT); return;
    case '{':  sendRawKey(0x21, MOD_RALT_ALTGR); return;
    case '}':  sendRawKey(0x2E, MOD_RALT_ALTGR); return;
    case '[':  sendRawKey(0x22, MOD_RALT_ALTGR); return;
    case ']':  sendRawKey(0x2D, MOD_RALT_ALTGR); return;
    case '|':  sendRawKey(0x23, MOD_RALT_ALTGR); return;
    case '\\': sendRawKey(0x25, MOD_RALT_ALTGR); return;
    default:
      _bleKeyboard->write((uint8_t)c);
      return;
  }
}

void HIDController::typeString(const String& str, KeyboardLayout layout, bool pressEnter) {
  if (!_bleKeyboard || !_bleKeyboard->isConnected()) {
    Serial.println("[HID] Cannot type: BLE Keyboard not connected.");
    return;
  }

  for (size_t i = 0; i < str.length(); i++) {
    char c = str[i];
    if (layout == LAYOUT_AZERTY) {
      sendCharAZERTY(c);
    } else {
      _bleKeyboard->write((uint8_t)c);
      delay(15);
    }
  }

  if (pressEnter) {
    delay(120);
    _bleKeyboard->write(KEY_RETURN);
    delay(50);
  }
  _bleKeyboard->releaseAll();
}

void HIDController::launchUrlFullScreen(const String& url, KeyboardLayout layout) {
  if (!_bleKeyboard || !_bleKeyboard->isConnected()) {
    Serial.println("[HID] Cannot launch: BLE Keyboard not connected.");
    return;
  }
  Serial.println("[HID] Executing Full-Screen Link Launch: " + url);

  // 1. Press Win + R to open Windows Run dialog
  _bleKeyboard->press(KEY_LEFT_GUI);
  _bleKeyboard->press('r');
  delay(120);
  _bleKeyboard->releaseAll();
  delay(450); // Pause for Windows Run box to appear

  // 2. Type URL and hit Enter
  typeString(url, layout, true);

  // 3. Give the PC browser time to launch, render, and acquire window focus
  Serial.println("[HID] Waiting 2.0s for browser window to launch...");
  delay(2000);

  // 4. Send F11 to toggle browser Full-Screen mode!
  Serial.println("[HID] Sending F11 Full-Screen keystroke!");
  _bleKeyboard->write(KEY_F11);
  delay(100);
  _bleKeyboard->releaseAll();
  Serial.println("[HID] Full-Screen command complete.");
}

