#pragma once
#include <Arduino.h>
#include <vector>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include "config.h"

struct Credential {
  String id;
  String label;
  String username;
  String password;
  String url;
};

class VaultManager {
public:
  VaultManager();
  bool begin();
  bool loadFromLittleFS();
  bool saveToLittleFS();
  int getCount() const;
  const Credential& getCredential(int index) const;
  void addCredential(const String& label, const String& username, const String& password, const String& url = "");
  void updateCredential(int index, const String& label, const String& username, const String& password, const String& url = "");
  void deleteCredential(int index);
  bool authenticate(const String& pin) const;
  void setMasterPin(const String& newPin);
  String getMasterPin() const;

  KeyboardLayout getKeyboardLayout() const;
  void setKeyboardLayout(KeyboardLayout layout);

private:
  std::vector<Credential> _credentials;
  String _masterPin;
  KeyboardLayout _keyboardLayout;
  const char* _vaultFilePath = "/vault.json";
  void seedDefaultCredentials();
};

extern VaultManager vault;
