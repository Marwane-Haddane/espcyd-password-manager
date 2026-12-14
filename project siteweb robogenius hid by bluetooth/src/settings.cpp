#include "settings.h"

SettingsManager settings;

SettingsManager::SettingsManager()
  : _bleName(DEFAULT_BLE_NAME),
    _wifiSsid(DEFAULT_WIFI_SSID),
    _wifiPass(DEFAULT_WIFI_PASS),
    _url(DEFAULT_LAUNCH_URL),
    _layout(LAYOUT_AZERTY) {}

bool SettingsManager::begin() {
  _prefs.begin("cyd_hid", false);
  _bleName = _prefs.getString("ble_name", DEFAULT_BLE_NAME);
  _wifiSsid = _prefs.getString("wifi_ssid", DEFAULT_WIFI_SSID);
  _wifiPass = _prefs.getString("wifi_pass", DEFAULT_WIFI_PASS);
  _url = _prefs.getString("launch_url", DEFAULT_LAUNCH_URL);
  _layout = (KeyboardLayout)_prefs.getInt("kb_layout", (int)LAYOUT_AZERTY);

  Serial.println("[Settings] Loaded persistent settings:");
  Serial.println("  BLE Name:  " + _bleName);
  Serial.println("  Wi-Fi SSID:" + _wifiSsid);
  Serial.println("  Launch URL:" + _url);
  Serial.println("  Layout:    " + String(_layout == LAYOUT_AZERTY ? "AZERTY" : "QWERTY"));
  return true;
}

String SettingsManager::getBleName() const {
  return _bleName;
}

void SettingsManager::setBleName(const String& name) {
  _bleName = name;
  _prefs.putString("ble_name", name);
}

String SettingsManager::getWifiSsid() const {
  return _wifiSsid;
}

void SettingsManager::setWifiSsid(const String& ssid) {
  _wifiSsid = ssid;
  _prefs.putString("wifi_ssid", ssid);
}

String SettingsManager::getWifiPass() const {
  return _wifiPass;
}

void SettingsManager::setWifiPass(const String& pass) {
  _wifiPass = pass;
  _prefs.putString("wifi_pass", pass);
}

String SettingsManager::getUrl() const {
  return _url;
}

void SettingsManager::setUrl(const String& url) {
  _url = url;
  _prefs.putString("launch_url", url);
}

KeyboardLayout SettingsManager::getKeyboardLayout() const {
  return _layout;
}

void SettingsManager::setKeyboardLayout(KeyboardLayout layout) {
  _layout = layout;
  _prefs.putInt("kb_layout", (int)layout);
}

