#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "settings.h"
#include "hid_controller.h"

class WebRemoteManager {
public:
  WebRemoteManager();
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
  void handleStatus();
  void handleLaunch();
  void handleSaveSettings();
};

extern WebRemoteManager webRemote;

