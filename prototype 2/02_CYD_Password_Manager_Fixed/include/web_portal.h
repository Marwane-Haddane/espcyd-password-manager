#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "vault.h"

#define WIFI_PORTAL_SSID "CYD-Vault"
#define WIFI_PORTAL_PASS "cydvault1234"

class WebPortalManager {
public:
  WebPortalManager();
  bool begin();
  void stop();
  void handleClient();
  bool isActive() const { return _active; }
  int getClientCount() const;

private:
  WebServer _server;
  bool _active;

  void setupRoutes();
  void handleRoot();
  void handleAuth();
  void handleGetCredentials();
  void handleAddCredential();
  void handleDeleteCredential();
};

extern WebPortalManager webPortal;

