#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include "config.h"
#include "settings.h"
#include "hid_controller.h"
#include "web_remote.h"
#include "ui.h"

// Hardware instances
TFT_eSPI tft = TFT_eSPI();
SPIClass touchSPI(HSPI);
XPT2046_Touchscreen touch(XPT2046_CS, XPT2046_IRQ);

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println("");
  Serial.println("========================================");
  Serial.println("  CYD BLUETOOTH HID FULL-SCREEN LINK REMOTE");
  Serial.println("========================================");

  // 1. Force Backlight On
  pinMode(TFT_BL_PIN, OUTPUT);
  digitalWrite(TFT_BL_PIN, HIGH);

  // 2. Initialize Touch SPI bus on HSPI
  touchSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  touch.begin(touchSPI);
  touch.setRotation(SCREEN_ROTATION);
  Serial.println("[Touch] XPT2046 Initialized on HSPI.");

  // 3. Initialize Persistent Settings
  settings.begin();

  // 4. Initialize Bluetooth Keyboard HID
  hidController.begin(settings.getBleName());

  // 5. Initialize Touch UI
  ui.begin();
  Serial.println("[System] Boot complete. Ready for remote link launching.");
}

void loop() {
  // Handle Wi-Fi Web Controller requests if portal is open
  if (webRemote.isActive()) {
    webRemote.handleClient();
  }

  // Monitor Bluetooth connection state
  static bool lastBleState = false;
  bool currentBleState = hidController.isConnected();
  if (currentBleState != lastBleState) {
    lastBleState = currentBleState;
    ui.setBleConnected(currentBleState);
    Serial.print("[BLE] Connection state changed: ");
    Serial.println(currentBleState ? "CONNECTED" : "PAIRING / DISCONNECTED");
  }

  // Handle Touch Screen Input
  if (touch.touched()) {
    TS_Point p = touch.getPoint();
    // Filter electrical noise
    if (p.z > 200) {
      int tx = map(p.x, TOUCH_X_MIN, TOUCH_X_MAX, 0, SCREEN_WIDTH);
      int ty = map(p.y, TOUCH_Y_MIN, TOUCH_Y_MAX, 0, SCREEN_HEIGHT);
      tx = constrain(tx, 0, SCREEN_WIDTH - 1);
      ty = constrain(ty, 0, SCREEN_HEIGHT - 1);

      Serial.print("[Touch] Point: (");
      Serial.print(tx);
      Serial.print(", ");
      Serial.print(ty);
      Serial.println(")");

      ui.handleTouch(tx, ty);

      // Debounce: Wait for finger to release
      unsigned long touchStart = millis();
      while (touch.touched() && (millis() - touchStart < 500)) {
        delay(15);
      }
      delay(40);
    }
  }

  delay(10);
}

