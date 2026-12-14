#include "vault.h"

VaultManager vault;

VaultManager::VaultManager() : _masterPin(DEFAULT_MASTER_PIN), _keyboardLayout(LAYOUT_AZERTY) {}

bool VaultManager::begin() {
  if (!LittleFS.begin(true)) {
    Serial.println("[LittleFS] Mount Failed, formatting...");
    if (!LittleFS.begin(true)) {
      Serial.println("[LittleFS] Critical Failure!");
      seedDefaultCredentials();
      return false;
    }
  }
  Serial.println("[LittleFS] Mounted successfully.");

  if (!LittleFS.exists(_vaultFilePath)) {
    Serial.println("[Vault] File not found. Creating default credentials...");
    seedDefaultCredentials();
    saveToLittleFS();
  } else {
    if (!loadFromLittleFS()) {
      Serial.println("[Vault] Failed to parse vault.json, reseeding defaults...");
      seedDefaultCredentials();
      saveToLittleFS();
    }
  }
  return true;
}

void VaultManager::seedDefaultCredentials() {
  _credentials.clear();
  _masterPin = DEFAULT_MASTER_PIN;
  _keyboardLayout = LAYOUT_AZERTY;
  _credentials.push_back({"1", "GitHub", "dev_coder", "ghp_secureToken99", "https://github.com/login"});
  _credentials.push_back({"2", "Gmail", "myname@gmail.com", "P@ssw0rdGoogle!", "https://accounts.google.com"});
  _credentials.push_back({"3", "YouTube", "yt_creator", "VideoVaultKey2026", "https://www.youtube.com"});
  _credentials.push_back({"4", "Canva", "design_pro@canva.com", "Canva#Design2026", "https://www.canva.com/login"});
}

bool VaultManager::loadFromLittleFS() {
  File file = LittleFS.open(_vaultFilePath, "r");
  if (!file) {
    Serial.println("[Vault] Failed to open vault file for reading.");
    return false;
  }
  DynamicJsonDocument doc(8192);
  DeserializationError error = deserializeJson(doc, file);
  file.close();
  if (error) {
    Serial.print("[Vault] deserializeJson error: ");
    Serial.println(error.c_str());
    return false;
  }
  if (doc.containsKey("pin")) {
    _masterPin = doc["pin"].as<String>();
  }
  if (doc.containsKey("layout")) {
    String l = doc["layout"].as<String>();
    _keyboardLayout = (l == "AZERTY") ? LAYOUT_AZERTY : LAYOUT_QWERTY;
  }
  _credentials.clear();
  JsonArray items = doc["credentials"].as<JsonArray>();
  for (JsonObject item : items) {
    Credential cred;
    cred.id = item["id"].as<String>();
    cred.label = item["label"].as<String>();
    cred.username = item["username"].as<String>();
    cred.password = item["password"].as<String>();
    if (item.containsKey("url")) {
      cred.url = item["url"].as<String>();
    } else {
      cred.url = "";
    }
    _credentials.push_back(cred);
  }
  Serial.printf("[Vault] Loaded %d credentials from LittleFS.\n", (int)_credentials.size());
  return true;
}

bool VaultManager::saveToLittleFS() {
  DynamicJsonDocument doc(8192);
  doc["pin"] = _masterPin;
  doc["layout"] = (_keyboardLayout == LAYOUT_AZERTY) ? "AZERTY" : "QWERTY";
  JsonArray items = doc.createNestedArray("credentials");
  for (const auto& cred : _credentials) {
    JsonObject item = items.createNestedObject();
    item["id"] = cred.id;
    item["label"] = cred.label;
    item["username"] = cred.username;
    item["password"] = cred.password;
    item["url"] = cred.url;
  }
  File file = LittleFS.open(_vaultFilePath, "w");
  if (!file) {
    Serial.println("[Vault] Failed to open vault file for writing.");
    return false;
  }
  if (serializeJson(doc, file) == 0) {
    Serial.println("[Vault] Failed to write JSON to file.");
    file.close();
    return false;
  }
  file.close();
  Serial.printf("[Vault] Successfully saved %d credentials to LittleFS.\n", (int)_credentials.size());
  return true;
}

int VaultManager::getCount() const {
  return (int)_credentials.size();
}

const Credential& VaultManager::getCredential(int index) const {
  static Credential emptyCred = {"0", "", "", "", ""};
  if (index >= 0 && index < (int)_credentials.size()) {
    return _credentials[index];
  }
  return emptyCred;
}

void VaultManager::addCredential(const String& label, const String& username, const String& password, const String& url) {
  String id = String(millis());
  _credentials.push_back({id, label, username, password, url});
  saveToLittleFS();
}

void VaultManager::updateCredential(int index, const String& label, const String& username, const String& password, const String& url) {
  if (index >= 0 && index < (int)_credentials.size()) {
    _credentials[index].label = label;
    _credentials[index].username = username;
    _credentials[index].password = password;
    _credentials[index].url = url;
    saveToLittleFS();
  }
}

void VaultManager::deleteCredential(int index) {
  if (index >= 0 && index < (int)_credentials.size()) {
    _credentials.erase(_credentials.begin() + index);
    saveToLittleFS();
  }
}

bool VaultManager::authenticate(const String& pin) const {
  return (pin == _masterPin);
}

void VaultManager::setMasterPin(const String& newPin) {
  _masterPin = newPin;
  saveToLittleFS();
}

String VaultManager::getMasterPin() const {
  return _masterPin;
}

KeyboardLayout VaultManager::getKeyboardLayout() const {
  return _keyboardLayout;
}

void VaultManager::setKeyboardLayout(KeyboardLayout layout) {
  _keyboardLayout = layout;
  saveToLittleFS();
}
