#pragma once
#include <Arduino.h>
#include <BleKeyboard.h>
#include "config.h"

class HIDController {
public:
  HIDController();
  void begin(const String& deviceName);
  bool isConnected() const;

  void typeString(const String& str, KeyboardLayout layout, bool pressEnter = false);
  void launchUrlFullScreen(const String& url, KeyboardLayout layout);
  void sendRawKey(uint8_t keycode, uint8_t modifiers = 0);
  void restartBLE(const String& newName);

private:
  BleKeyboard* _bleKeyboard;
  bool _initialized;
  void sendCharAZERTY(char c);
};

extern HIDController hidController;

