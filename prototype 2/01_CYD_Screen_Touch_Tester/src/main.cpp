#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>

#define TFT_BL_PIN   21
#define XPT2046_IRQ  36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK  25
#define XPT2046_CS   33

#define SCREEN_WIDTH  320
#define SCREEN_HEIGHT 240
#define SCREEN_ROTATION 1

TFT_eSPI tft = TFT_eSPI();
SPIClass touchSPI(HSPI);
XPT2046_Touchscreen touch(XPT2046_CS, XPT2046_IRQ);

int testBtnX = 20;
int testBtnY = 160;
int testBtnW = 130;
int testBtnH = 50;

int clearBtnX = 170;
int clearBtnY = 160;
int clearBtnW = 130;
int clearBtnH = 50;

int touchCount = 0;

void drawUI() {
  tft.fillScreen(TFT_BLACK);
  
  // Outer frame boundary check (proves full 320x240 without any static band)
  tft.drawRect(0, 0, 320, 240, TFT_RED);
  tft.drawRect(1, 1, 318, 238, TFT_GREEN);
  tft.drawRect(2, 2, 316, 236, TFT_CYAN);

  // Title
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextDatum(TC_DATUM);
  tft.drawString("CYD 2432S028R TEST", 160, 10);

  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("Full 320x240 ILI9341 + XPT2046 Touch", 160, 32);
  tft.drawString("Touch screen to draw crosshairs / test buttons", 160, 48);

  // Button 1: Test Button
  tft.fillRoundRect(testBtnX, testBtnY, testBtnW, testBtnH, 6, TFT_NAVY);
  tft.drawRoundRect(testBtnX, testBtnY, testBtnW, testBtnH, 6, TFT_CYAN);
  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("TEST BTN", testBtnX + testBtnW/2, testBtnY + testBtnH/2);

  // Button 2: Clear Canvas Button
  tft.fillRoundRect(clearBtnX, clearBtnY, clearBtnW, clearBtnH, 6, TFT_MAROON);
  tft.drawRoundRect(clearBtnX, clearBtnY, clearBtnW, clearBtnH, 6, TFT_RED);
  tft.setTextColor(TFT_WHITE, TFT_MAROON);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("CLEAR", clearBtnX + clearBtnW/2, clearBtnY + clearBtnH/2);

  // Stats Box
  tft.drawRect(20, 65, 280, 80, TFT_DARKGREY);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextDatum(TL_DATUM);
  tft.drawString("Raw XPT: Waiting for touch...", 30, 75);
  tft.drawString("Mapped:  Waiting for touch...", 30, 95);
  tft.drawString("Events:  0 registered", 30, 115);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("");
  Serial.println("======================================");
  Serial.println("   CYD HARDWARE DIAGNOSTIC TESTER   ");
  Serial.println("======================================");

  // 1. Backlight
  pinMode(TFT_BL_PIN, OUTPUT);
  digitalWrite(TFT_BL_PIN, HIGH);

  // 2. Display Init
  tft.init();
  tft.setRotation(SCREEN_ROTATION);
  tft.setSwapBytes(true);

  // 3. Touch Init on dedicated HSPI bus
  touchSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  touch.begin(touchSPI);
  touch.setRotation(SCREEN_ROTATION);

  drawUI();
  Serial.println("[Setup] Ready. Touch screen to test.");
}

void loop() {
  if (touch.touched()) {
    TS_Point p = touch.getPoint();

    // Map raw touch coordinates
    int tx = map(p.x, 3800, 200, 0, SCREEN_WIDTH);
    int ty = map(p.y, 240, 3800, 0, SCREEN_HEIGHT);
    tx = constrain(tx, 0, SCREEN_WIDTH - 1);
    ty = constrain(ty, 0, SCREEN_HEIGHT - 1);

    touchCount++;

    Serial.print("[Touch #");
    Serial.print(touchCount);
    Serial.print("] Raw: (");
    Serial.print(p.x);
    Serial.print(", ");
    Serial.print(p.y);
    Serial.print(", z=");
    Serial.print(p.z);
    Serial.print(") -> Mapped: (");
    Serial.print(tx);
    Serial.print(", ");
    Serial.print(ty);
    Serial.println(")");

    // Update Stats Box
    tft.fillRect(21, 66, 278, 78, TFT_BLACK);
    tft.setTextSize(1);
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(String("Raw XPT: X=") + p.x + " Y=" + p.y + " Z=" + p.z, 30, 75);
    tft.drawString(String("Mapped:  X=") + tx + " Y=" + ty, 30, 95);
    tft.drawString(String("Events:  ") + touchCount + " registered (OK)", 30, 115);

    // Draw touch dot & crosshair
    tft.drawCircle(tx, ty, 4, TFT_MAGENTA);
    tft.fillCircle(tx, ty, 2, TFT_WHITE);

    // Check Test Button hit
    if (tx >= testBtnX && tx <= testBtnX + testBtnW && ty >= testBtnY && ty <= testBtnY + testBtnH) {
      tft.fillRoundRect(testBtnX, testBtnY, testBtnW, testBtnH, 6, TFT_GREEN);
      tft.setTextColor(TFT_BLACK, TFT_GREEN);
      tft.setTextSize(2);
      tft.setTextDatum(MC_DATUM);
      tft.drawString("PRESSED!", testBtnX + testBtnW/2, testBtnY + testBtnH/2);
      delay(200);
      tft.fillRoundRect(testBtnX, testBtnY, testBtnW, testBtnH, 6, TFT_NAVY);
      tft.drawRoundRect(testBtnX, testBtnY, testBtnW, testBtnH, 6, TFT_CYAN);
      tft.setTextColor(TFT_WHITE, TFT_NAVY);
      tft.drawString("TEST BTN", testBtnX + testBtnW/2, testBtnY + testBtnH/2);
    }

    // Check Clear Button hit
    if (tx >= clearBtnX && tx <= clearBtnX + clearBtnW && ty >= clearBtnY && ty <= clearBtnY + clearBtnH) {
      drawUI();
    }

    delay(100);
  }
}
