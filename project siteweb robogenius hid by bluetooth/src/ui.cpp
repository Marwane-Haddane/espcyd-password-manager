#include "ui.h"

UIManager ui(tft);

// ==================== BUTTON IMPLEMENTATION ====================
void Button::draw(TFT_eSPI& tft, bool pressed) const {
  if (!isVisible) return;
  uint16_t bg = pressed ? COLOR_PRIMARY : bgColor;
  uint16_t fg = pressed ? COLOR_BG : textColor;
  uint16_t border = pressed ? COLOR_TEXT_LIGHT : borderColor;

  tft.fillRoundRect(x, y, w, h, 4, bg);
  tft.drawRoundRect(x, y, w, h, 4, border);
  tft.setTextColor(fg, bg);
  tft.setTextSize(textSize);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(label, x + w / 2, y + h / 2);
}

bool Button::contains(int tx, int ty) const {
  return isVisible && (tx >= (x - 2) && tx <= (x + w + 2) && ty >= (y - 2) && ty <= (y + h + 2));
}

// ==================== UI MANAGER IMPLEMENTATION ====================
UIManager::UIManager(TFT_eSPI& display)
  : _tft(display),
    _currentState(SCREEN_MAIN),
    _bleConnected(false),
    _editField(FIELD_URL),
    _keyboardBuffer(""),
    _kbShift(false),
    _kbSymbols(false) {}

void UIManager::begin() {
  _tft.init();
  _tft.setRotation(SCREEN_ROTATION);
  _tft.setSwapBytes(true);
  showMainScreen();
}

void UIManager::setBleConnected(bool connected) {
  if (_bleConnected != connected) {
    _bleConnected = connected;
    if (_currentState == SCREEN_MAIN) {
      renderMainScreen();
    }
  }
}

void UIManager::drawLogo(int x, int y, int size) {
  int cx = x + size / 2;
  int cy = y + size / 2;
  _tft.drawRoundRect(cx - 12, cy - 9, 24, 18, 3, COLOR_PRIMARY);
  _tft.drawFastHLine(cx - 10, cy - 3, 20, COLOR_CARD_BORDER);
  _tft.fillCircle(cx - 7, cy - 6, 1, COLOR_DANGER);
  _tft.fillCircle(cx - 3, cy - 6, 1, COLOR_WARNING);
  _tft.fillCircle(cx + 1, cy - 6, 1, COLOR_SUCCESS);
  _tft.drawFastHLine(cx - 5, cy + 12, 10, COLOR_TEXT_MUTED);
  _tft.drawFastVLine(cx, cy + 9, 3, COLOR_TEXT_MUTED);
}

void UIManager::showNotification(const String& msg, uint16_t color) {
  _tft.fillRoundRect(16, 95, 288, 48, 6, color);
  _tft.drawRoundRect(16, 95, 288, 48, 6, COLOR_TEXT_LIGHT);
  _tft.setTextColor(COLOR_TEXT_LIGHT, color);
  _tft.setTextSize(2);
  _tft.setTextDatum(MC_DATUM);
  _tft.drawString(msg, 160, 119);
  delay(800);
}

// ==================== SCREEN 1: MAIN LAUNCHER ====================
void UIManager::showMainScreen() {
  _currentState = SCREEN_MAIN;
  renderMainScreen();
}

void UIManager::renderMainScreen() {
  _tft.fillScreen(COLOR_BG);
  drawLogo(282, 4, 26);

  // Top Bar
  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_BG);
  _tft.setTextSize(2);
  _tft.setTextDatum(TL_DATUM);
  _tft.drawString("CYD LINK", 8, 8);

  uint16_t bleColor = _bleConnected ? COLOR_SUCCESS : COLOR_WARNING;
  _tft.fillRoundRect(110, 6, 56, 22, 3, bleColor);
  _tft.setTextColor(COLOR_TEXT_LIGHT, bleColor);
  _tft.setTextSize(1);
  _tft.setTextDatum(MC_DATUM);
  _tft.drawString(_bleConnected ? "BLE: ON" : "BLE: PAIR", 138, 17);

  // Layout Button [ FR ] / [ EN ]
  bool isFr = (settings.getKeyboardLayout() == LAYOUT_AZERTY);
  Button btnLayout(172, 5, 48, 24, isFr ? "FR" : "EN", COLOR_CARD, COLOR_PRIMARY, COLOR_PRIMARY, 2);
  btnLayout.draw(_tft);

  // Status icon / info
  Button btnInfo(226, 5, 48, 24, "INFO", COLOR_CARD, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 1);
  btnInfo.draw(_tft);

  _tft.drawFastHLine(10, 33, 300, COLOR_CARD_BORDER);

  // URL Display Card
  _tft.fillRoundRect(10, 38, 224, 38, 4, COLOR_CARD);
  _tft.drawRoundRect(10, 38, 224, 38, 4, COLOR_CARD_BORDER);
  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_CARD);
  _tft.setTextSize(1);
  _tft.setTextDatum(TL_DATUM);
  _tft.drawString("Target Website URL:", 16, 42);

  String url = settings.getUrl();
  if (url.length() > 24) {
    url = url.substring(0, 22) + "..";
  }
  _tft.setTextColor(COLOR_PRIMARY, COLOR_CARD);
  _tft.setTextSize(1);
  _tft.drawString(url, 16, 58);

  Button btnEdit(240, 38, 70, 38, "EDIT", COLOR_BTN_BG, COLOR_PRIMARY, COLOR_CARD_BORDER, 1);
  btnEdit.draw(_tft);

  // Big Launch Button
  Button btnLaunch(10, 84, 300, 46, "LAUNCH (FULL SCREEN F11)", COLOR_PRIMARY, COLOR_BG, COLOR_PRIMARY, 2);
  btnLaunch.draw(_tft);

  // Quick Presets
  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_BG);
  _tft.setTextSize(1);
  _tft.setTextDatum(TL_DATUM);
  _tft.drawString("Quick Presets:", 10, 137);

  Button btnYt(10, 150, 96, 36, "YouTube", COLOR_CARD, COLOR_DANGER, COLOR_CARD_BORDER, 1);
  Button btnGg(112, 150, 96, 36, "Google", COLOR_CARD, COLOR_PRIMARY, COLOR_CARD_BORDER, 1);
  Button btnTw(214, 150, 96, 36, "Twitch", COLOR_CARD, 0xAF1F, COLOR_CARD_BORDER, 1);
  btnYt.draw(_tft);
  btnGg.draw(_tft);
  btnTw.draw(_tft);

  // Bottom Controls
  Button btnWifi(10, 196, 146, 36, "WI-FI REMOTE", COLOR_CARD, COLOR_SUCCESS, COLOR_SUCCESS, 1);
  Button btnSet(164, 196, 146, 36, "SETTINGS", COLOR_CARD, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 1);
  btnWifi.draw(_tft);
  btnSet.draw(_tft);
}

void UIManager::handleMainTouch(int x, int y) {
  // Layout toggle
  Button btnLayout(172, 5, 48, 24, "");
  if (btnLayout.contains(x, y)) {
    KeyboardLayout next = (settings.getKeyboardLayout() == LAYOUT_AZERTY) ? LAYOUT_QWERTY : LAYOUT_AZERTY;
    settings.setKeyboardLayout(next);
    showNotification(next == LAYOUT_AZERTY ? "LAYOUT: FR (AZERTY)" : "LAYOUT: EN (QWERTY)", COLOR_PRIMARY);
    renderMainScreen();
    return;
  }

  // Info
  Button btnInfo(226, 5, 48, 24, "");
  if (btnInfo.contains(x, y)) {
    showNotification(_bleConnected ? "PC CONNECTED!" : "PAIR BLUETOOTH ON PC", _bleConnected ? COLOR_SUCCESS : COLOR_WARNING);
    renderMainScreen();
    return;
  }

  // Edit Link
  Button btnEdit(240, 38, 70, 38, "");
  Button boxUrl(10, 38, 224, 38, "");
  if (btnEdit.contains(x, y) || boxUrl.contains(x, y)) {
    showKeyboardScreen(FIELD_URL);
    return;
  }

  // Launch Button (Full Screen F11)
  Button btnLaunch(10, 84, 300, 46, "");
  if (btnLaunch.contains(x, y)) {
    btnLaunch.draw(_tft, true);
    if (!hidController.isConnected()) {
      showNotification("PAIR 'CYD REMOTE' BLE!", COLOR_WARNING);
      renderMainScreen();
      return;
    }
    showNotification("LAUNCHING ON PC...", COLOR_PRIMARY);
    hidController.launchUrlFullScreen(settings.getUrl(), settings.getKeyboardLayout());
    renderMainScreen();
    return;
  }

  // Presets
  Button btnYt(10, 150, 96, 36, "");
  Button btnGg(112, 150, 96, 36, "");
  Button btnTw(214, 150, 96, 36, "");

  if (btnYt.contains(x, y)) {
    settings.setUrl("https://www.youtube.com");
    renderMainScreen();
    return;
  }
  if (btnGg.contains(x, y)) {
    settings.setUrl("https://www.google.com");
    renderMainScreen();
    return;
  }
  if (btnTw.contains(x, y)) {
    settings.setUrl("https://www.twitch.tv");
    renderMainScreen();
    return;
  }

  // Bottom Controls
  Button btnWifi(10, 196, 146, 36, "");
  Button btnSet(164, 196, 146, 36, "");

  if (btnWifi.contains(x, y)) {
    showWifiPortalScreen();
    return;
  }
  if (btnSet.contains(x, y)) {
    showSettingsScreen();
    return;
  }
}

// ==================== SCREEN 2: KEYBOARD ====================
void UIManager::showKeyboardScreen(TargetField field) {
  _currentState = SCREEN_KEYBOARD;
  _editField = field;
  if (field == FIELD_URL) {
    _keyboardBuffer = settings.getUrl();
  } else if (field == FIELD_BLE_NAME) {
    _keyboardBuffer = settings.getBleName();
  }
  _kbShift = false;
  _kbSymbols = false;
  renderKeyboardScreen();
}

void UIManager::renderKeyboardScreen() {
  _tft.fillScreen(COLOR_BG);

  _tft.setTextColor(COLOR_PRIMARY, COLOR_BG);
  _tft.setTextSize(1);
  _tft.setTextDatum(TL_DATUM);
  _tft.drawString(_editField == FIELD_URL ? "ENTER WEBSITE URL:" : "ENTER BLUETOOTH NAME:", 10, 6);

  _tft.fillRoundRect(10, 18, 300, 26, 3, COLOR_CARD);
  _tft.drawRoundRect(10, 18, 300, 26, 3, COLOR_PRIMARY);
  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_CARD);
  _tft.setTextSize(1);

  String disp = _keyboardBuffer + "_";
  if (disp.length() > 32) {
    disp = ".." + disp.substring(disp.length() - 30);
  }
  _tft.drawString(disp, 16, 26);

  const char* normalRows[3][10] = {
    {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"},
    {"a", "s", "d", "f", "g", "h", "j", "k", "l", ":"},
    {"z", "x", "c", "v", "b", "n", "m", ".", "/", "-"}
  };
  const char* shiftRows[3][10] = {
    {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"},
    {"A", "S", "D", "F", "G", "H", "J", "K", "L", ":"},
    {"Z", "X", "C", "V", "B", "N", "M", ".", "_", "?"}
  };
  const char* symbolRows[3][10] = {
    {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"},
    {"!", "@", "#", "$", "%", "&", "*", "(", ")", "="},
    {"~", "+", ";", ",", "<", ">", "[", "]", "{", "}"}
  };

  int startY = 48;
  int keyW = 28;
  int keyH = 32;
  int gapX = 3;
  int gapY = 3;

  for (int r = 0; r < 3; r++) {
    int startX = 6;
    for (int c = 0; c < 10; c++) {
      int kx = startX + c * (keyW + gapX);
      int ky = startY + r * (keyH + gapY);
      const char* keyChar = _kbSymbols ? symbolRows[r][c] : (_kbShift ? shiftRows[r][c] : normalRows[r][c]);
      Button kbBtn(kx, ky, keyW, keyH, keyChar, COLOR_CARD, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 1);
      kbBtn.draw(_tft);
    }
  }

  // Row 4 Shortcuts & Controls
  int row4Y = startY + 3 * (keyH + gapY);
  Button btnMode(6, row4Y, 48, 34, _kbSymbols ? "ABC" : "123", COLOR_BTN_BG, COLOR_WARNING, COLOR_CARD_BORDER, 1);
  Button btnShift(57, row4Y, 48, 34, _kbShift ? "CAPS" : "shift", _kbShift ? COLOR_PRIMARY : COLOR_BTN_BG, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 1);
  Button btnDotCom(108, row4Y, 48, 34, ".com", COLOR_CARD, COLOR_PRIMARY, COLOR_CARD_BORDER, 1);
  Button btnHttps(159, row4Y, 48, 34, "https:", COLOR_CARD, COLOR_PRIMARY, COLOR_CARD_BORDER, 1);
  Button btnBksp(210, row4Y, 46, 34, "<--", COLOR_DANGER, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 1);
  Button btnDone(259, row4Y, 55, 34, "DONE", COLOR_SUCCESS, COLOR_BG, COLOR_SUCCESS, 1);

  btnMode.draw(_tft);
  btnShift.draw(_tft);
  btnDotCom.draw(_tft);
  btnHttps.draw(_tft);
  btnBksp.draw(_tft);
  btnDone.draw(_tft);

  // Row 5: Clear / Space
  int row5Y = row4Y + 37;
  Button btnClear(6, row5Y, 80, 22, "CLEAR", COLOR_BTN_BG, COLOR_DANGER, COLOR_CARD_BORDER, 1);
  Button btnSpace(90, row5Y, 140, 22, "SPACE", COLOR_CARD, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 1);
  Button btnCancel(234, row5Y, 80, 22, "CANCEL", COLOR_BTN_BG, COLOR_TEXT_MUTED, COLOR_CARD_BORDER, 1);
  btnClear.draw(_tft);
  btnSpace.draw(_tft);
  btnCancel.draw(_tft);
}

void UIManager::handleKeyboardTouch(int x, int y) {
  const char* normalRows[3][10] = {
    {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"},
    {"a", "s", "d", "f", "g", "h", "j", "k", "l", ":"},
    {"z", "x", "c", "v", "b", "n", "m", ".", "/", "-"}
  };
  const char* shiftRows[3][10] = {
    {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"},
    {"A", "S", "D", "F", "G", "H", "J", "K", "L", ":"},
    {"Z", "X", "C", "V", "B", "N", "M", ".", "_", "?"}
  };
  const char* symbolRows[3][10] = {
    {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"},
    {"!", "@", "#", "$", "%", "&", "*", "(", ")", "="},
    {"~", "+", ";", ",", "<", ">", "[", "]", "{", "}"}
  };

  int startY = 48;
  int keyW = 28;
  int keyH = 32;
  int gapX = 3;
  int gapY = 3;

  for (int r = 0; r < 3; r++) {
    int startX = 6;
    for (int c = 0; c < 10; c++) {
      int kx = startX + c * (keyW + gapX);
      int ky = startY + r * (keyH + gapY);
      Button kbBtn(kx, ky, keyW, keyH, "");
      if (kbBtn.contains(x, y)) {
        const char* keyChar = _kbSymbols ? symbolRows[r][c] : (_kbShift ? shiftRows[r][c] : normalRows[r][c]);
        _keyboardBuffer += keyChar;
        renderKeyboardScreen();
        return;
      }
    }
  }

  int row4Y = startY + 3 * (keyH + gapY);
  Button btnMode(6, row4Y, 48, 34, "");
  Button btnShift(57, row4Y, 48, 34, "");
  Button btnDotCom(108, row4Y, 48, 34, "");
  Button btnHttps(159, row4Y, 48, 34, "");
  Button btnBksp(210, row4Y, 46, 34, "");
  Button btnDone(259, row4Y, 55, 34, "");

  if (btnMode.contains(x, y)) {
    _kbSymbols = !_kbSymbols;
    renderKeyboardScreen();
    return;
  }
  if (btnShift.contains(x, y)) {
    _kbShift = !_kbShift;
    renderKeyboardScreen();
    return;
  }
  if (btnDotCom.contains(x, y)) {
    _keyboardBuffer += ".com";
    renderKeyboardScreen();
    return;
  }
  if (btnHttps.contains(x, y)) {
    if (!_keyboardBuffer.startsWith("https://")) {
      _keyboardBuffer = "https://" + _keyboardBuffer;
    }
    renderKeyboardScreen();
    return;
  }
  if (btnBksp.contains(x, y)) {
    if (_keyboardBuffer.length() > 0) {
      _keyboardBuffer.remove(_keyboardBuffer.length() - 1);
      renderKeyboardScreen();
    }
    return;
  }
  if (btnDone.contains(x, y)) {
    if (_editField == FIELD_URL) {
      if (_keyboardBuffer.length() > 0) settings.setUrl(_keyboardBuffer);
      showMainScreen();
    } else if (_editField == FIELD_BLE_NAME) {
      if (_keyboardBuffer.length() > 0) {
        settings.setBleName(_keyboardBuffer);
        hidController.restartBLE(_keyboardBuffer);
      }
      showSettingsScreen();
    }
    return;
  }

  int row5Y = row4Y + 37;
  Button btnClear(6, row5Y, 80, 22, "");
  Button btnSpace(90, row5Y, 140, 22, "");
  Button btnCancel(234, row5Y, 80, 22, "");

  if (btnClear.contains(x, y)) {
    _keyboardBuffer = "";
    renderKeyboardScreen();
    return;
  }
  if (btnSpace.contains(x, y)) {
    _keyboardBuffer += " ";
    renderKeyboardScreen();
    return;
  }
  if (btnCancel.contains(x, y)) {
    if (_editField == FIELD_URL) showMainScreen();
    else showSettingsScreen();
    return;
  }
}

// ==================== SCREEN 3: WI-FI PORTAL ====================
void UIManager::showWifiPortalScreen() {
  _currentState = SCREEN_WIFI_PORTAL;
  webRemote.begin();
  renderWifiPortalScreen();
}

void UIManager::renderWifiPortalScreen() {
  _tft.fillScreen(COLOR_BG);
  drawLogo(282, 4, 26);

  _tft.setTextColor(COLOR_PRIMARY, COLOR_BG);
  _tft.setTextSize(2);
  _tft.setTextDatum(TL_DATUM);
  _tft.drawString("WI-FI CONTROLLER", 8, 8);

  _tft.drawFastHLine(10, 32, 300, COLOR_CARD_BORDER);

  _tft.fillRoundRect(12, 40, 296, 134, 6, COLOR_CARD);
  _tft.drawRoundRect(12, 40, 296, 134, 6, COLOR_PRIMARY);

  _tft.setTextSize(1);
  _tft.setTextDatum(TL_DATUM);

  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_CARD);
  _tft.drawString("1. Connect Phone/PC to Wi-Fi:", 20, 48);
  _tft.setTextColor(COLOR_PRIMARY, COLOR_CARD);
  _tft.setTextSize(2);
  _tft.drawString(settings.getWifiSsid(), 20, 60);

  _tft.setTextSize(1);
  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_CARD);
  _tft.drawString("2. Wi-Fi Password:", 20, 84);
  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_CARD);
  _tft.setTextSize(2);
  _tft.drawString(settings.getWifiPass(), 20, 96);

  _tft.setTextSize(1);
  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_CARD);
  _tft.drawString("3. Open Browser to:", 20, 120);
  _tft.setTextColor(COLOR_SUCCESS, COLOR_CARD);
  _tft.setTextSize(2);
  _tft.drawString("http://192.168.4.1", 20, 132);

  // Client count
  _tft.setTextSize(1);
  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_BG);
  _tft.setTextDatum(MC_DATUM);
  String clientStatus = "Devices Connected: " + String(webRemote.getClientCount());
  _tft.drawString(clientStatus, 160, 184);

  // Exit button
  Button btnExit(20, 198, 280, 36, "EXIT & STOP WI-FI", COLOR_DANGER, COLOR_TEXT_LIGHT, COLOR_TEXT_LIGHT, 1);
  btnExit.draw(_tft);
}

void UIManager::handleWifiPortalTouch(int x, int y) {
  Button btnExit(20, 198, 280, 36, "");
  if (btnExit.contains(x, y)) {
    btnExit.draw(_tft, true);
    webRemote.stop();
    showNotification("WI-FI STOPPED", COLOR_SUCCESS);
    showMainScreen();
    return;
  }
}

// ==================== SCREEN 4: SETTINGS ====================
void UIManager::showSettingsScreen() {
  _currentState = SCREEN_SETTINGS;
  renderSettingsScreen();
}

void UIManager::renderSettingsScreen() {
  _tft.fillScreen(COLOR_BG);
  drawLogo(282, 4, 26);

  _tft.setTextColor(COLOR_PRIMARY, COLOR_BG);
  _tft.setTextSize(2);
  _tft.setTextDatum(TL_DATUM);
  _tft.drawString("SETTINGS", 8, 8);
  _tft.drawFastHLine(10, 32, 300, COLOR_CARD_BORDER);

  // BLE Name Card
  _tft.fillRoundRect(10, 40, 205, 52, 4, COLOR_CARD);
  _tft.drawRoundRect(10, 40, 205, 52, 4, COLOR_CARD_BORDER);
  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_CARD);
  _tft.setTextSize(1);
  _tft.drawString("Bluetooth Name:", 16, 46);
  _tft.setTextColor(COLOR_PRIMARY, COLOR_CARD);
  _tft.setTextSize(2);
  String bName = settings.getBleName();
  if (bName.length() > 14) bName = bName.substring(0, 12) + "..";
  _tft.drawString(bName, 16, 62);

  Button btnRename(220, 40, 90, 52, "RENAME", COLOR_BTN_BG, COLOR_PRIMARY, COLOR_CARD_BORDER, 1);
  btnRename.draw(_tft);

  // Wi-Fi Info Card
  _tft.fillRoundRect(10, 100, 300, 52, 4, COLOR_CARD);
  _tft.drawRoundRect(10, 100, 300, 52, 4, COLOR_CARD_BORDER);
  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_CARD);
  _tft.setTextSize(1);
  _tft.drawString("Wi-Fi Access Point Name & Pass:", 16, 106);
  _tft.setTextColor(COLOR_SUCCESS, COLOR_CARD);
  _tft.setTextSize(1);
  _tft.drawString("SSID: " + settings.getWifiSsid() + "  |  PASS: " + settings.getWifiPass(), 16, 126);

  // Back Button
  Button btnBack(20, 186, 280, 42, "< BACK TO LAUNCHER", COLOR_PRIMARY, COLOR_BG, COLOR_PRIMARY, 2);
  btnBack.draw(_tft);
}

void UIManager::handleSettingsTouch(int x, int y) {
  Button btnRename(220, 40, 90, 52, "");
  if (btnRename.contains(x, y)) {
    showKeyboardScreen(FIELD_BLE_NAME);
    return;
  }

  Button btnBack(20, 186, 280, 42, "");
  if (btnBack.contains(x, y)) {
    showMainScreen();
    return;
  }
}

// ==================== DISPATCHER ====================
void UIManager::handleTouch(int tx, int ty) {
  switch (_currentState) {
    case SCREEN_MAIN:
      handleMainTouch(tx, ty);
      break;
    case SCREEN_KEYBOARD:
      handleKeyboardTouch(tx, ty);
      break;
    case SCREEN_WIFI_PORTAL:
      handleWifiPortalTouch(tx, ty);
      break;
    case SCREEN_SETTINGS:
      handleSettingsTouch(tx, ty);
      break;
  }
}

