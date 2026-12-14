#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <BleKeyboard.h>
#include "config.h"
#include "vault.h"
#include "ui.h"
#include "web_portal.h"

// Hardware instances
TFT_eSPI tft = TFT_eSPI();
// FIX: Using HSPI prevents conflict with TFT_eSPI which uses VSPI
SPIClass touchSPI(HSPI);
XPT2046_Touchscreen touch(XPT2046_CS, XPT2046_IRQ);
BleKeyboard bleKeyboard(BLE_DEVICE_NAME, "CYD Security Lab", 100);

// Modifiers for low-level HID reports
#define MOD_NONE        0x00
#define MOD_LSHIFT      0x02
#define MOD_RALT_ALTGR  0x40

void sendRawHID(uint8_t keycode, uint8_t modifiers) {
  KeyReport report = {0};
  report.modifiers = modifiers;
  report.keys[0] = keycode;
  bleKeyboard.sendReport(&report);
  delay(12);
  memset(&report, 0, sizeof(KeyReport));
  bleKeyboard.sendReport(&report);
  delay(12);
}

void sendCharAZERTY(char c) {
  // Lowercase letters a-z
  if (c >= 'a' && c <= 'z') {
    switch (c) {
      case 'a': sendRawHID(0x14, MOD_NONE); return; // US Q
      case 'm': sendRawHID(0x33, MOD_NONE); return; // US ;
      case 'q': sendRawHID(0x04, MOD_NONE); return; // US A
      case 'w': sendRawHID(0x1D, MOD_NONE); return; // US Z
      case 'z': sendRawHID(0x1A, MOD_NONE); return; // US W
      default:
        sendRawHID(0x04 + (c - 'a'), MOD_NONE);
        return;
    }
  }

  // Uppercase letters A-Z
  if (c >= 'A' && c <= 'Z') {
    switch (c) {
      case 'A': sendRawHID(0x14, MOD_LSHIFT); return;
      case 'M': sendRawHID(0x33, MOD_LSHIFT); return;
      case 'Q': sendRawHID(0x04, MOD_LSHIFT); return;
      case 'W': sendRawHID(0x1D, MOD_LSHIFT); return;
      case 'Z': sendRawHID(0x1A, MOD_LSHIFT); return;
      default:
        sendRawHID(0x04 + (c - 'A'), MOD_LSHIFT);
        return;
    }
  }

  // Digits 0-9 (French AZERTY requires Shift on top row)
  if (c >= '1' && c <= '9') {
    sendRawHID(0x1E + (c - '1'), MOD_LSHIFT);
    return;
  }
  if (c == '0') {
    sendRawHID(0x27, MOD_LSHIFT);
    return;
  }

  // Punctuation and Symbols
  switch (c) {
    case ' ':  sendRawHID(0x2C, MOD_NONE); return;       // Space
    case '@':  sendRawHID(0x27, MOD_RALT_ALTGR); return; // AltGr + 0
    case '.':  sendRawHID(0x36, MOD_LSHIFT); return;     // Shift + comma key
    case ',':  sendRawHID(0x10, MOD_NONE); return;       // US M key
    case ';':  sendRawHID(0x36, MOD_NONE); return;       // US comma key
    case ':':  sendRawHID(0x37, MOD_NONE); return;       // US period key
    case '/':  sendRawHID(0x37, MOD_LSHIFT); return;     // Shift + US period key
    case '!':  sendRawHID(0x38, MOD_NONE); return;       // US slash key
    case '?':  sendRawHID(0x10, MOD_LSHIFT); return;     // Shift + US M key
    case '-':  sendRawHID(0x23, MOD_NONE); return;       // Key 6
    case '_':  sendRawHID(0x25, MOD_NONE); return;       // Key 8
    case '+':  sendRawHID(0x2E, MOD_LSHIFT); return;     // Shift + '=' key
    case '=':  sendRawHID(0x2E, MOD_NONE); return;       // '=' key
    case '*':  sendRawHID(0x55, MOD_NONE); return;       // Keypad *
    case '#':  sendRawHID(0x20, MOD_RALT_ALTGR); return; // AltGr + 3
    case '&':  sendRawHID(0x1E, MOD_NONE); return;       // Key 1
    case '\"': sendRawHID(0x20, MOD_NONE); return;       // Key 3
    case '\'': sendRawHID(0x21, MOD_NONE); return;       // Key 4
    case '(':  sendRawHID(0x22, MOD_NONE); return;       // Key 5
    case ')':  sendRawHID(0x2D, MOD_NONE); return;       // Key )
    case '$':  sendRawHID(0x30, MOD_NONE); return;       // Key $
    case '%':  sendRawHID(0x34, MOD_LSHIFT); return;     // Shift + %
    case '{':  sendRawHID(0x21, MOD_RALT_ALTGR); return; // AltGr + 4
    case '}':  sendRawHID(0x2E, MOD_RALT_ALTGR); return; // AltGr + =
    case '[':  sendRawHID(0x22, MOD_RALT_ALTGR); return; // AltGr + 5
    case ']':  sendRawHID(0x2D, MOD_RALT_ALTGR); return; // AltGr + )
    case '|':  sendRawHID(0x23, MOD_RALT_ALTGR); return; // AltGr + 6
    case '\\': sendRawHID(0x25, MOD_RALT_ALTGR); return; // AltGr + 8
    case '<':  sendRawHID(0x64, MOD_NONE); return;       // ISO key
    case '>':  sendRawHID(0x64, MOD_LSHIFT); return;     // Shift + ISO key
    case '~':
      sendRawHID(0x1F, MOD_RALT_ALTGR); // AltGr + 2
      sendRawHID(0x2C, MOD_NONE);       // Space to commit dead key
      return;
    case '^':
      sendRawHID(0x2F, MOD_NONE);       // Key ^
      sendRawHID(0x2C, MOD_NONE);       // Space to commit dead key
      return;
    default:
      bleKeyboard.write((uint8_t)c);
      return;
  }
}

void typeString(const String& str, KeyboardLayout layout, bool pressEnter) {
  if (!bleKeyboard.isConnected()) {
    Serial.println("[AUTO-TYPE] Warning: BLE Keyboard not connected to PC.");
    Serial.println("[AUTO-TYPE] Pair 'CYD Vault' in PC Bluetooth Settings.");
    return;
  }

  delay(350); // Pause to ensure target window is active

  for (size_t i = 0; i < str.length(); i++) {
    char c = str[i];
    if (layout == LAYOUT_AZERTY) {
      sendCharAZERTY(c);
    } else {
      bleKeyboard.write((uint8_t)c);
      delay(15);
    }
  }

  if (pressEnter) {
    delay(150);
    bleKeyboard.write(KEY_RETURN);
    delay(50);
  }

  bleKeyboard.releaseAll();
}

void onSingleType(const String& text, bool pressEnter) {
  Serial.print("[AUTO-TYPE] Single typing (len=");
  Serial.print(text.length());
  Serial.print(", enter=");
  Serial.print(pressEnter ? "yes" : "no");
  Serial.println(")...");

  KeyboardLayout layout = vault.getKeyboardLayout();
  typeString(text, layout, pressEnter);
}

void injectOpenBrowserUrl(const String& url) {
  if (!bleKeyboard.isConnected()) {
    Serial.println("[BROWSER] Warning: BLE Keyboard not connected to PC.");
    return;
  }
  Serial.print("[BROWSER] Opening URL on PC: ");
  Serial.println(url);

  // Press Win + R to open Windows Run dialog
  bleKeyboard.press(KEY_LEFT_GUI);
  bleKeyboard.press('r');
  delay(120);
  bleKeyboard.releaseAll();
  delay(400); // Allow Run dialog to open and gain focus

  KeyboardLayout layout = vault.getKeyboardLayout();
  typeString(url, layout, true);
}

void injectPcClipboardCopy(const String& targetField) {
  if (!bleKeyboard.isConnected()) {
    Serial.println("[RUBBER-DUCKY] Warning: BLE Keyboard not connected to PC.");
    return;
  }
  Serial.print("[RUBBER-DUCKY] In-memory PC clipboard copy for ");
  Serial.println(targetField);

  // 1. Send Ctrl + C to copy whatever text is currently selected on the PC screen
  // Hold key for 120ms so Windows application message queue registers it cleanly
  bleKeyboard.press(KEY_LEFT_CTRL);
  bleKeyboard.press('c');
  delay(120);
  bleKeyboard.releaseAll();
  delay(350); // Pause for Windows clipboard subsystem to store the copied text

  // 2. Press Win + R to open Windows Run dialog
  bleKeyboard.press(KEY_LEFT_GUI);
  bleKeyboard.press('r');
  delay(120);
  bleKeyboard.releaseAll();
  delay(450); // Allow Run dialog to open and gain focus

  // 3. PowerShell in-memory one-liner that reads clipboard safely without crashing on null
  // DtrEnable=$false prevents resetting the ESP32, and sleep ensures data is sent before port closes
  String cmd = "powershell -w h -c \"$c=([string](Get-Clipboard)).Trim();[IO.Ports.SerialPort]::GetPortNames()|%{try{$s=new-object IO.Ports.SerialPort $_,115200;$s.DtrEnable=$false;$s.open();$s.writeline('SET_" + targetField + ":'+$c);sleep -m 50;$s.close()}catch{}}\"";

  KeyboardLayout layout = vault.getKeyboardLayout();
  typeString(cmd, layout, true);
}

void onPasteCredential(const String& username, const String& password) {
  Serial.println("[AUTO-TYPE] Initiating credential auto-type...");
  KeyboardLayout layout = vault.getKeyboardLayout();
  if (bleKeyboard.isConnected()) {
    typeString(username, layout, false);
    delay(180);
    bleKeyboard.write(KEY_TAB);
    delay(180);
    typeString(password, layout, true);
    Serial.println("[AUTO-TYPE] Keystrokes sent successfully.");
  } else {
    Serial.println("[AUTO-TYPE] Warning: BLE Keyboard not connected to PC.");
    Serial.println("[AUTO-TYPE] Pair 'CYD Vault' in PC Bluetooth Settings.");
  }
  Serial.print("[AUTO_TYPE_DATA]:");
  Serial.print(username);
  Serial.print("\t");
  Serial.println(password);
}

void processSerialInput() {
  if (Serial.available() > 0) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) return;
    if (line == "PING") {
      Serial.println("PONG:CYD_VAULT_OK");
    } else if (line.startsWith("SET_USER:")) {
      String data = line.substring(9);
      ui.receiveClipboardData("USER", data);
    } else if (line.startsWith("SET_PASS:")) {
      String data = line.substring(9);
      ui.receiveClipboardData("PASS", data);
    } else if (line.startsWith("SET_LABEL:")) {
      String data = line.substring(10);
      ui.receiveClipboardData("LABEL", data);
    } else if (line.startsWith("SET_URL:")) {
      String data = line.substring(8);
      ui.receiveClipboardData("URL", data);
    } else if (line.startsWith("SET_PIN:")) {
      String newPin = line.substring(8);
      vault.setMasterPin(newPin);
      Serial.println("[VAULT] Master PIN updated successfully.");
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("");
  Serial.println("========================================");
  Serial.println("   CYD ESP32 HARDWARE PASSWORD MANAGER   ");
  Serial.println("========================================");

  // 1. Force Backlight On
  pinMode(TFT_BL_PIN, OUTPUT);
  digitalWrite(TFT_BL_PIN, HIGH);

  // 2. Initialize Touch SPI bus on HSPI
  touchSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  touch.begin(touchSPI);
  touch.setRotation(SCREEN_ROTATION);
  Serial.println("[Touch] XPT2046 Initialized on HSPI.");

  // 3. Initialize LittleFS & Vault Database
  vault.begin();

  // 4. Initialize BLE Keyboard
  Serial.println("[BLE] Starting BLE Keyboard advertising as 'CYD Vault'...");
  bleKeyboard.begin();
  bleKeyboard.setDelay(15);

  // 5. Initialize UI & Register Callbacks
  ui.setPasteCallback(onPasteCredential);
  ui.setSingleTypeCallback(onSingleType);
  ui.setOpenBrowserCallback(injectOpenBrowserUrl);
  ui.setPcCopyCallback(injectPcClipboardCopy);
  ui.begin();
  Serial.println("[System] Boot complete. Ready for user interaction.");
}

void loop() {
  if (webPortal.isActive()) {
    webPortal.handleClient();
  }
  static bool lastBleState = false;
  bool currentBleState = bleKeyboard.isConnected();
  if (currentBleState != lastBleState) {
    lastBleState = currentBleState;
    ui.setBleConnected(currentBleState);
    Serial.print("[BLE] State changed: ");
    Serial.println(currentBleState ? "CONNECTED" : "ADVERTISING");
  }

  if (touch.touched()) {
    TS_Point p = touch.getPoint();
    // Filter out low-pressure electrical noise (floating jitter)
    if (p.z > 200) {
      int tx = map(p.x, TOUCH_X_MIN, TOUCH_X_MAX, 0, SCREEN_WIDTH);
      int ty = map(p.y, TOUCH_Y_MIN, TOUCH_Y_MAX, 0, SCREEN_HEIGHT);
      tx = constrain(tx, 0, SCREEN_WIDTH - 1);
      ty = constrain(ty, 0, SCREEN_HEIGHT - 1);

      Serial.print("[Touch] Screen: (");
      Serial.print(tx);
      Serial.print(", ");
      Serial.print(ty);
      Serial.print(") Raw: (");
      Serial.print(p.x);
      Serial.print(", ");
      Serial.print(p.y);
      Serial.print(", z=");
      Serial.print(p.z);
      Serial.println(")");

      ui.handleTouch(tx, ty);

      // Debounce: Wait for finger to lift off the screen (max 500ms)
      // This completely prevents accidental double clicks!
      unsigned long touchStart = millis();
      while (touch.touched() && (millis() - touchStart < 500)) {
        delay(15);
      }
      delay(40); // Brief release debounce
    }
  }

  processSerialInput();
  delay(10);
}
