#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "config.h"

class SettingsManager {
public:
  SettingsManager();
  bool begin();

  String getBleName() const;
  void setBleName(const String& name);

  String getWifiSsid() const;
  void setWifiSsid(const String& ssid);

  String getWifiPass() const;
  void setWifiPass(const String& pass);

  String getUrl() const;
  void setUrl(const String& url);

  KeyboardLayout getKeyboardLayout() const;
  void setKeyboardLayout(KeyboardLayout layout);

private:
  Preferences _prefs;
  String _bleName;
  String _wifiSsid;
  String _wifiPass;
  String _url;
  KeyboardLayout _layout;
};

extern SettingsManager settings;

