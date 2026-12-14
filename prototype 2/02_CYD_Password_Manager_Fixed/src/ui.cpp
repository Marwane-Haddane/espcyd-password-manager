#include "ui.h"
#include "logo.h"
#include "web_portal.h"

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
    _currentState(SCREEN_WELCOME),
    _bleConnected(false),
    _enteredPin(""),
    _pinAttempts(0),
    _currentVaultPage(0),
    _editingIndex(-1),
    _inputLabel(""),
    _inputUser(""),
    _inputPass(""),
    _inputUrl(""),
    _showPassword(false),
    _waitingSerialClipboard(false),
    _activeField(FIELD_LABEL),
    _keyboardBuffer(""),
    _kbShift(false),
    _kbSymbols(false),
    _pasteCallback(nullptr),
    _singleTypeCallback(nullptr),
    _openBrowserCallback(nullptr),
    _pcCopyCallback(nullptr) {}

void UIManager::begin() {
  _tft.init();
  _tft.setRotation(SCREEN_ROTATION);
  _tft.setSwapBytes(true);
  showWelcomeScreen();
}

void UIManager::setBleConnected(bool connected) {
  if (_bleConnected != connected) {
    _bleConnected = connected;
    if (_currentState == SCREEN_VAULT) {
      renderVaultScreen();
    }
  }
}

void UIManager::drawStaticLogo(int x, int y, int size) {
  _tft.fillRoundRect(x - 2, y - 2, size + 4, size + 4, 4, COLOR_CARD);
  _tft.drawRoundRect(x - 2, y - 2, size + 4, size + 4, 4, COLOR_PRIMARY);

  // If custom logo array is populated, draw it
  if (pgm_read_word(&my_logo_array[0]) != 0) {
    for (int r = 0; r < size; r++) {
      int srcY = (r * 150) / size;
      for (int c = 0; c < size; c++) {
        int srcX = (c * 150) / size;
        uint16_t col = pgm_read_word(&my_logo_array[srcY * 150 + srcX]);
        _tft.drawPixel(x + c, y + r, col);
      }
    }
    return;
  }

  // Otherwise draw crisp cybersecurity padlock icon
  int cx = x + size / 2;
  int cy = y + size / 2;
  _tft.drawCircle(cx, cy - 4, 6, COLOR_TEXT_LIGHT);
  _tft.drawCircle(cx, cy - 4, 5, COLOR_TEXT_LIGHT);
  _tft.fillRect(cx - 7, cy - 2, 14, 5, COLOR_CARD);
  _tft.fillRoundRect(cx - 8, cy - 2, 16, 12, 2, COLOR_PRIMARY);
  _tft.fillCircle(cx, cy + 2, 2, COLOR_BG);
  _tft.drawFastVLine(cx, cy + 3, 4, COLOR_BG);
}

void UIManager::flashError(const String& message) {
  _tft.fillRoundRect(20, 95, 280, 45, 6, COLOR_DANGER);
  _tft.drawRoundRect(20, 95, 280, 45, 6, COLOR_TEXT_LIGHT);
  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_DANGER);
  _tft.setTextSize(2);
  _tft.setTextDatum(MC_DATUM);
  _tft.drawString(message, 160, 117);
  delay(800);
}

void UIManager::showNotification(const String& message, uint16_t color) {
  _tft.fillRoundRect(20, 95, 280, 45, 6, color);
  _tft.drawRoundRect(20, 95, 280, 45, 6, COLOR_TEXT_LIGHT);
  _tft.setTextColor(COLOR_TEXT_LIGHT, color);
  _tft.setTextSize(2);
  _tft.setTextDatum(MC_DATUM);
  _tft.drawString(message, 160, 117);
  delay(700);
}

void UIManager::showWelcomeScreen() {
  _currentState = SCREEN_WELCOME;
  renderWelcomeScreen();
}

void UIManager::renderWelcomeScreen() {
  _tft.fillScreen(COLOR_BG);
  drawStaticLogo(280, 6, 34);

  _tft.setTextColor(COLOR_PRIMARY, COLOR_BG);
  _tft.setTextSize(1);
  _tft.setTextDatum(TL_DATUM);
  _tft.drawString("CYD HARDWARE VAULT", 12, 10);

  _tft.setTextSize(3);
  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_BG);
  _tft.setTextDatum(MC_DATUM);
  _tft.drawString("WELCOME", 160, 65);

  _tft.setTextSize(1);
  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_BG);
  _tft.drawString("Let's manage your keys", 160, 105);
  _tft.drawString("or your secrets.", 160, 120);

  Button btnStart(60, 155, 200, 48, "LET'S START", COLOR_PRIMARY, COLOR_BG, COLOR_TEXT_LIGHT, 2);
  btnStart.draw(_tft);

  _tft.setTextSize(1);
  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_BG);
  _tft.setTextDatum(BC_DATUM);
  _tft.drawString("ESP32-WROOM BLE / LittleFS v1.0", 160, 232);
}

void UIManager::handleWelcomeTouch(int x, int y) {
  Button btnStart(60, 155, 200, 48, "LET'S START");
  if (btnStart.contains(x, y)) {
    btnStart.draw(_tft, true);
    delay(120);
    showPinEntryScreen();
  }
}

void UIManager::showPinEntryScreen() {
  _currentState = SCREEN_PIN_ENTRY;
  _enteredPin = "";
  renderPinEntryScreen();
}

void UIManager::renderPinEntryScreen() {
  _tft.fillScreen(COLOR_BG);
  drawStaticLogo(280, 6, 34);

  _tft.setTextColor(COLOR_PRIMARY, COLOR_BG);
  _tft.setTextSize(2);
  _tft.setTextDatum(TL_DATUM);
  _tft.drawString("SECURITY LOCK", 12, 10);

  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_BG);
  _tft.setTextSize(1);
  _tft.drawString("Enter Master Password:", 12, 32);

  renderPinDisplay();

  int startX = 24;
  int startY = 82;
  int btnW = 86;
  int btnH = 34;
  int gapX = 7;
  int gapY = 4;

  const char* keys[4][3] = {
    {"1", "2", "3"},
    {"4", "5", "6"},
    {"7", "8", "9"},
    {"DEL", "0", "OK"}
  };

  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 3; c++) {
      int bx = startX + c * (btnW + gapX);
      int by = startY + r * (btnH + gapY);
      const char* keyLabel = keys[r][c];
      uint16_t bg = COLOR_CARD;
      uint16_t fg = COLOR_TEXT_LIGHT;
      uint16_t border = COLOR_CARD_BORDER;

      if (strcmp(keyLabel, "OK") == 0) {
        bg = COLOR_SUCCESS;
      } else if (strcmp(keyLabel, "DEL") == 0 || strcmp(keyLabel, "CLR") == 0) {
        bg = COLOR_DANGER;
      }

      Button keyBtn(bx, by, btnW, btnH, keyLabel, bg, fg, border, 2);
      keyBtn.draw(_tft);
    }
  }
}

void UIManager::renderPinDisplay() {
  _tft.fillRoundRect(24, 46, 272, 30, 4, COLOR_CARD);
  _tft.drawRoundRect(24, 46, 272, 30, 4, COLOR_CARD_BORDER);
  _tft.setTextDatum(MC_DATUM);
  _tft.setTextSize(2);
  _tft.setTextColor(COLOR_PRIMARY, COLOR_CARD);

  String pinDisplay = "";
  for (int i = 0; i < (int)_enteredPin.length(); i++) {
    pinDisplay += "* ";
  }
  int maxSlots = (_enteredPin.length() > 4) ? _enteredPin.length() : 4;
  for (int i = _enteredPin.length(); i < maxSlots; i++) {
    pinDisplay += "- ";
  }
  _tft.drawString(pinDisplay, 160, 61);
}

void UIManager::handlePinEntryTouch(int x, int y) {
  int startX = 24;
  int startY = 82;
  int btnW = 86;
  int btnH = 34;
  int gapX = 7;
  int gapY = 4;

  const char* keys[4][3] = {
    {"1", "2", "3"},
    {"4", "5", "6"},
    {"7", "8", "9"},
    {"DEL", "0", "OK"}
  };

  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 3; c++) {
      int bx = startX + c * (btnW + gapX);
      int by = startY + r * (btnH + gapY);
      Button keyBtn(bx, by, btnW, btnH, keys[r][c]);

      if (keyBtn.contains(x, y)) {
        String val = keys[r][c];

        // Visual press feedback
        keyBtn.draw(_tft, true);
        delay(60);
        keyBtn.draw(_tft, false);

        Serial.print("[PIN Keypad] Tapped: '");
        Serial.print(val);
        Serial.print("' at (");
        Serial.print(x);
        Serial.print(", ");
        Serial.print(y);
        Serial.println(")");

        if (val == "DEL" || val == "CLR") {
          if (_enteredPin.length() > 0) {
            _enteredPin.remove(_enteredPin.length() - 1);
          }
          renderPinDisplay();
        } else if (val == "OK") {
          Serial.print("[PIN Auth] Checking PIN: '");
          Serial.print(_enteredPin);
          Serial.println("'");
          if (vault.authenticate(_enteredPin)) {
            _enteredPin = "";
            showNotification("UNLOCKED", COLOR_SUCCESS);
            showVaultScreen(0);
          } else {
            flashError("WRONG PIN!");
            _enteredPin = "";
            renderPinEntryScreen();
          }
        } else {
          if (_enteredPin.length() < 8) {
            _enteredPin += val;
            renderPinDisplay();
          }
        }
        return;
      }
    }
  }
}

void UIManager::showVaultScreen(int page) {
  _currentState = SCREEN_VAULT;
  _currentVaultPage = page;
  renderVaultScreen();
}

void UIManager::renderVaultScreen() {
  _tft.fillScreen(COLOR_BG);
  drawStaticLogo(282, 4, 26);

  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_BG);
  _tft.setTextSize(2);
  _tft.setTextDatum(TL_DATUM);
  _tft.drawString("Vault (" + String(vault.getCount()) + ")", 8, 8);

  uint16_t bleColor = _bleConnected ? COLOR_SUCCESS : COLOR_WARNING;
  _tft.fillRoundRect(110, 6, 54, 22, 3, bleColor);
  _tft.setTextColor(COLOR_TEXT_LIGHT, bleColor);
  _tft.setTextSize(1);
  _tft.setTextDatum(MC_DATUM);
  _tft.drawString(_bleConnected ? "BLE: ON" : "BLE: PAIR", 137, 17);

  // Keyboard Layout toggle button [ FR ] / [ EN ]
  bool isFr = (vault.getKeyboardLayout() == LAYOUT_AZERTY);
  Button btnLayout(168, 5, 48, 24, isFr ? "FR" : "EN", COLOR_CARD, COLOR_PRIMARY, COLOR_PRIMARY, 2);
  btnLayout.draw(_tft);

  // Lock button
  Button btnLock(220, 5, 56, 24, "LOCK", COLOR_DANGER, COLOR_TEXT_LIGHT, COLOR_TEXT_LIGHT, 1);
  btnLock.draw(_tft);

  _tft.drawFastHLine(10, 34, 300, COLOR_CARD_BORDER);

  int totalItems = vault.getCount();
  int startIdx = _currentVaultPage * ITEMS_PER_PAGE;
  int endIdx = min(startIdx + ITEMS_PER_PAGE, totalItems);

  if (totalItems == 0) {
    _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_BG);
    _tft.setTextSize(1);
    _tft.setTextDatum(MC_DATUM);
    _tft.drawString("Vault is empty. Tap '+ ADD NEW' below.", 160, 100);
  } else {
    for (int i = startIdx; i < endIdx; i++) {
      int rowSlot = i - startIdx;
      int itemY = 40 + (rowSlot * 50);
      const Credential& cred = vault.getCredential(i);

      // Card area (tap to edit)
      _tft.fillRoundRect(10, itemY, 172, 44, 4, COLOR_CARD);
      _tft.drawRoundRect(10, itemY, 172, 44, 4, COLOR_CARD_BORDER);

      _tft.setTextColor(COLOR_PRIMARY, COLOR_CARD);
      _tft.setTextSize(2);
      _tft.setTextDatum(TL_DATUM);
      String dispLabel = cred.label;
      if (dispLabel.length() > 12) {
        dispLabel = dispLabel.substring(0, 11) + "..";
      }
      _tft.drawString(dispLabel, 16, itemY + 5);

      _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_CARD);
      _tft.setTextSize(1);
      String dispUser = cred.username;
      if (dispUser.length() > 22) {
        dispUser = dispUser.substring(0, 20) + "..";
      }
      _tft.drawString(dispUser, 16, itemY + 26);

      // [ USER ] button
      Button btnUser(186, itemY, 58, 44, "USER", COLOR_PRIMARY, COLOR_BG, COLOR_PRIMARY, 1);
      btnUser.draw(_tft);

      // [ PASS ] button
      Button btnPass(248, itemY, 62, 44, "PASS", COLOR_SUCCESS, COLOR_TEXT_LIGHT, COLOR_SUCCESS, 1);
      btnPass.draw(_tft);
    }
  }

  int totalPages = (totalItems + ITEMS_PER_PAGE - 1) / ITEMS_PER_PAGE;
  if (totalPages <= 0) totalPages = 1;

  if (totalPages > 1) {
    Button btnPrev(10, 198, 36, 36, "<", (_currentVaultPage > 0) ? COLOR_CARD : COLOR_BG, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 2);
    Button btnNext(48, 198, 36, 36, ">", (_currentVaultPage < totalPages - 1) ? COLOR_CARD : COLOR_BG, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 2);
    Button btnAdd(86, 198, 138, 36, "+ ADD", COLOR_PRIMARY, COLOR_BG, COLOR_TEXT_LIGHT, 2);
    Button btnSync(226, 198, 84, 36, "PHONE", COLOR_CARD, COLOR_PRIMARY, COLOR_PRIMARY, 1);
    btnPrev.draw(_tft);
    btnNext.draw(_tft);
    btnAdd.draw(_tft);
    btnSync.draw(_tft);
  } else {
    Button btnAdd(10, 198, 205, 36, "+ ADD NEW", COLOR_PRIMARY, COLOR_BG, COLOR_TEXT_LIGHT, 2);
    Button btnSync(220, 198, 90, 36, "PHONE", COLOR_CARD, COLOR_PRIMARY, COLOR_PRIMARY, 1);
    btnAdd.draw(_tft);
    btnSync.draw(_tft);
  }
}

void UIManager::handleVaultTouch(int x, int y) {
  Button btnLayout(168, 5, 48, 24, "LAYOUT");
  if (btnLayout.contains(x, y)) {
    KeyboardLayout current = vault.getKeyboardLayout();
    KeyboardLayout next = (current == LAYOUT_AZERTY) ? LAYOUT_QWERTY : LAYOUT_AZERTY;
    vault.setKeyboardLayout(next);
    showNotification(next == LAYOUT_AZERTY ? "LAYOUT: FR (AZERTY)" : "LAYOUT: EN (QWERTY)", COLOR_PRIMARY);
    renderVaultScreen();
    return;
  }

  Button btnLock(220, 5, 56, 24, "LOCK");
  if (btnLock.contains(x, y)) {
    showPinEntryScreen();
    return;
  }

  int totalItems = vault.getCount();
  int startIdx = _currentVaultPage * ITEMS_PER_PAGE;
  int endIdx = min(startIdx + ITEMS_PER_PAGE, totalItems);
  int totalPages = (totalItems + ITEMS_PER_PAGE - 1) / ITEMS_PER_PAGE;
  if (totalPages <= 0) totalPages = 1;

  for (int i = startIdx; i < endIdx; i++) {
    int rowSlot = i - startIdx;
    int itemY = 40 + (rowSlot * 50);

    Button btnUser(186, itemY, 58, 44, "USER");
    if (btnUser.contains(x, y)) {
      btnUser.draw(_tft, true);
      const Credential& cred = vault.getCredential(i);
      if (_bleConnected) {
        showNotification("TYPING USER...", COLOR_PRIMARY);
      } else {
        showNotification("PAIR 'CYD VAULT' BLE!", COLOR_WARNING);
      }
      if (_singleTypeCallback) {
        _singleTypeCallback(cred.username, true);
      }
      renderVaultScreen();
      return;
    }

    Button btnPass(248, itemY, 62, 44, "PASS");
    if (btnPass.contains(x, y)) {
      btnPass.draw(_tft, true);
      const Credential& cred = vault.getCredential(i);
      if (_bleConnected) {
        showNotification("TYPING PASS...", COLOR_SUCCESS);
      } else {
        showNotification("PAIR 'CYD VAULT' BLE!", COLOR_WARNING);
      }
      if (_singleTypeCallback) {
        _singleTypeCallback(cred.password, true);
      }
      renderVaultScreen();
      return;
    }

    Button cardArea(10, itemY, 172, 44, "");
    if (cardArea.contains(x, y)) {
      showAddCredentialScreen(i);
      return;
    }
  }

  if (totalPages > 1) {
    Button btnPrev(10, 198, 36, 36, "<");
    Button btnNext(48, 198, 36, 36, ">");
    Button btnAdd(86, 198, 138, 36, "+ ADD");
    Button btnSync(226, 198, 84, 36, "PHONE");

    if (btnPrev.contains(x, y) && _currentVaultPage > 0) {
      _currentVaultPage--;
      renderVaultScreen();
      return;
    }
    if (btnNext.contains(x, y) && _currentVaultPage < totalPages - 1) {
      _currentVaultPage++;
      renderVaultScreen();
      return;
    }
    if (btnAdd.contains(x, y)) {
      showAddCredentialScreen(-1);
      return;
    }
    if (btnSync.contains(x, y)) {
      btnSync.draw(_tft, true);
      showPhoneSyncScreen();
      return;
    }
  } else {
    Button btnAdd(10, 198, 205, 36, "+ ADD NEW");
    Button btnSync(220, 198, 90, 36, "PHONE");
    if (btnAdd.contains(x, y)) {
      showAddCredentialScreen(-1);
      return;
    }
    if (btnSync.contains(x, y)) {
      btnSync.draw(_tft, true);
      showPhoneSyncScreen();
      return;
    }
  }
}

void UIManager::showAddCredentialScreen(int editIndex) {
  _currentState = SCREEN_ADD_CREDENTIAL;
  _editingIndex = editIndex;
  _showPassword = false;
  _waitingSerialClipboard = false;

  if (editIndex >= 0 && editIndex < vault.getCount()) {
    const Credential& cred = vault.getCredential(editIndex);
    _inputLabel = cred.label;
    _inputUser = cred.username;
    _inputPass = cred.password;
    _inputUrl = cred.url;
  } else {
    _inputLabel = "";
    _inputUser = "";
    _inputPass = "";
    _inputUrl = "";
  }

  renderAddCredentialScreen();
}

void UIManager::renderAddCredentialScreen() {
  _tft.fillScreen(COLOR_BG);
  drawStaticLogo(280, 4, 26);

  _tft.setTextColor(COLOR_PRIMARY, COLOR_BG);
  _tft.setTextSize(2);
  _tft.setTextDatum(TL_DATUM);
  _tft.drawString((_editingIndex >= 0) ? "Edit Entry" : "New Entry", 10, 8);

  if (_editingIndex >= 0) {
    Button btnOpenUrl(136, 5, 134, 24, "OPEN URL", COLOR_PRIMARY, COLOR_BG, COLOR_PRIMARY, 1);
    btnOpenUrl.draw(_tft);
  }

  _tft.drawFastHLine(10, 32, 300, COLOR_CARD_BORDER);

  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_BG);
  _tft.setTextSize(1);
  _tft.drawString("Label:", 10, 38);
  _tft.fillRoundRect(10, 50, 210, 26, 3, COLOR_CARD);
  _tft.drawRoundRect(10, 50, 210, 26, 3, COLOR_CARD_BORDER);
  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_CARD);
  _tft.drawString(_inputLabel.length() > 0 ? _inputLabel : "(tap KB to type)", 16, 58);

  Button btnKbLabel(226, 50, 84, 26, "TYPE KB", COLOR_BTN_BG, COLOR_PRIMARY, COLOR_CARD_BORDER, 1);
  btnKbLabel.draw(_tft);

  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_BG);
  _tft.drawString("Username / Email:", 10, 82);
  _tft.fillRoundRect(10, 94, 200, 26, 3, COLOR_CARD);
  _tft.drawRoundRect(10, 94, 200, 26, 3, COLOR_CARD_BORDER);
  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_CARD);
  _tft.drawString(_inputUser.length() > 0 ? _inputUser : "(tap KB / PC)", 16, 102);

  Button btnPcUser(216, 94, 94, 26, "COPY PC", COLOR_BTN_BG, COLOR_WARNING, COLOR_CARD_BORDER, 1);
  btnPcUser.draw(_tft);

  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_BG);
  _tft.drawString("Password:", 10, 126);
  _tft.fillRoundRect(10, 138, 160, 26, 3, COLOR_CARD);
  _tft.drawRoundRect(10, 138, 160, 26, 3, COLOR_CARD_BORDER);
  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_CARD);

  String displayPass = "";
  if (_showPassword) {
    displayPass = _inputPass;
  } else {
    for (int i = 0; i < (int)_inputPass.length(); i++) displayPass += "*";
  }
  _tft.drawString(displayPass.length() > 0 ? displayPass : "(tap KB / PC)", 16, 146);

  Button btnEye(176, 138, 34, 26, _showPassword ? "HIDE" : "EYE", COLOR_CARD, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 1);
  btnEye.draw(_tft);

  Button btnPcPass(216, 138, 94, 26, "COPY PC", COLOR_BTN_BG, COLOR_WARNING, COLOR_CARD_BORDER, 1);
  btnPcPass.draw(_tft);

  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_BG);
  _tft.setTextSize(1);
  String urlDisplay = _inputUrl.length() > 0 ? ("URL: " + _inputUrl) : "URL: (auto or set via Phone Sync)";
  if (urlDisplay.length() > 38) urlDisplay = urlDisplay.substring(0, 35) + "...";
  _tft.drawString(urlDisplay, 10, 172);

  if (_editingIndex >= 0) {
    Button btnDel(10, 192, 60, 38, "DEL", COLOR_DANGER, COLOR_TEXT_LIGHT, COLOR_TEXT_LIGHT, 1);
    Button btnCancel(76, 192, 110, 38, "CANCEL", COLOR_CARD, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 1);
    Button btnSave(192, 192, 118, 38, "SAVE", COLOR_SUCCESS, COLOR_TEXT_LIGHT, COLOR_TEXT_LIGHT, 2);
    btnDel.draw(_tft);
    btnCancel.draw(_tft);
    btnSave.draw(_tft);
  } else {
    Button btnCancel(20, 192, 130, 38, "CANCEL", COLOR_CARD, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 2);
    Button btnSave(170, 192, 130, 38, "SAVE", COLOR_SUCCESS, COLOR_TEXT_LIGHT, COLOR_TEXT_LIGHT, 2);
    btnCancel.draw(_tft);
    btnSave.draw(_tft);
  }
}

void UIManager::handleAddCredentialTouch(int x, int y) {
  if (_editingIndex >= 0) {
    Button btnOpenUrl(136, 5, 134, 24, "");
    if (btnOpenUrl.contains(x, y)) {
      btnOpenUrl.draw(_tft, true);
      String targetUrl = _inputUrl;
      if (targetUrl.length() == 0) {
        targetUrl = "https://www." + _inputLabel + ".com";
      }
      if (_openBrowserCallback) {
        showNotification("LAUNCHING PC BROWSER...", COLOR_PRIMARY);
        _openBrowserCallback(targetUrl);
      } else {
        showNotification("BLE NOT CONNECTED", COLOR_WARNING);
      }
      renderAddCredentialScreen();
      return;
    }
  }

  Button btnKbLabel(226, 50, 84, 26, "");
  Button boxLabel(10, 50, 210, 26, "");
  if (btnKbLabel.contains(x, y) || boxLabel.contains(x, y)) {
    showKeyboardModal(FIELD_LABEL);
    return;
  }

  Button btnPcUser(216, 94, 94, 26, "");
  Button boxUser(10, 94, 200, 26, "");
  if (btnPcUser.contains(x, y)) {
    btnPcUser.draw(_tft, true);
    if (!_bleConnected) {
      flashError("BLE NOT CONNECTED");
      renderAddCredentialScreen();
      return;
    }
    _activeField = FIELD_USERNAME;
    _waitingSerialClipboard = true;
    showNotification("COPYING FROM PC...", COLOR_PRIMARY);
    if (_pcCopyCallback) {
      _pcCopyCallback("USER");
    }
    Serial.println("[CMD:REQUEST_CLIPBOARD:USERNAME]");
    renderAddCredentialScreen();
    return;
  }
  if (boxUser.contains(x, y)) {
    showKeyboardModal(FIELD_USERNAME);
    return;
  }

  Button btnEye(176, 138, 34, 26, "");
  Button btnPcPass(216, 138, 94, 26, "");
  Button boxPass(10, 138, 160, 26, "");
  if (btnEye.contains(x, y)) {
    _showPassword = !_showPassword;
    renderAddCredentialScreen();
    return;
  }
  if (btnPcPass.contains(x, y)) {
    btnPcPass.draw(_tft, true);
    if (!_bleConnected) {
      flashError("BLE NOT CONNECTED");
      renderAddCredentialScreen();
      return;
    }
    _activeField = FIELD_PASSWORD;
    _waitingSerialClipboard = true;
    showNotification("COPYING FROM PC...", COLOR_SUCCESS);
    if (_pcCopyCallback) {
      _pcCopyCallback("PASS");
    }
    Serial.println("[CMD:REQUEST_CLIPBOARD:PASSWORD]");
    renderAddCredentialScreen();
    return;
  }
  if (boxPass.contains(x, y)) {
    showKeyboardModal(FIELD_PASSWORD);
    return;
  }

  if (_editingIndex >= 0) {
    Button btnDel(10, 192, 60, 38, "");
    Button btnCancel(76, 192, 110, 38, "");
    Button btnSave(192, 192, 118, 38, "");
    if (btnDel.contains(x, y)) {
      vault.deleteCredential(_editingIndex);
      showNotification("DELETED", COLOR_DANGER);
      showVaultScreen(0);
      return;
    }
    if (btnCancel.contains(x, y)) {
      showVaultScreen(_currentVaultPage);
      return;
    }
    if (btnSave.contains(x, y)) {
      if (_inputLabel.length() == 0) {
        flashError("LABEL REQUIRED!");
        renderAddCredentialScreen();
        return;
      }
      vault.updateCredential(_editingIndex, _inputLabel, _inputUser, _inputPass, _inputUrl);
      showNotification("SAVED", COLOR_SUCCESS);
      showVaultScreen(_currentVaultPage);
      return;
    }
  } else {
    Button btnCancel(20, 192, 130, 38, "");
    Button btnSave(170, 192, 130, 38, "");
    if (btnCancel.contains(x, y)) {
      showVaultScreen(_currentVaultPage);
      return;
    }
    if (btnSave.contains(x, y)) {
      if (_inputLabel.length() == 0) {
        flashError("LABEL REQUIRED!");
        renderAddCredentialScreen();
        return;
      }
      vault.addCredential(_inputLabel, _inputUser, _inputPass, _inputUrl);
      showNotification("SAVED", COLOR_SUCCESS);
      showVaultScreen(0);
      return;
    }
  }
}

void UIManager::showKeyboardModal(InputTargetField targetField) {
  _currentState = SCREEN_KEYBOARD_MODAL;
  _activeField = targetField;
  if (targetField == FIELD_LABEL) _keyboardBuffer = _inputLabel;
  else if (targetField == FIELD_USERNAME) _keyboardBuffer = _inputUser;
  else if (targetField == FIELD_PASSWORD) _keyboardBuffer = _inputPass;
  _kbShift = false;
  _kbSymbols = false;
  renderKeyboardModal();
}

void UIManager::renderKeyboardModal() {
  _tft.fillScreen(COLOR_BG);
  drawStaticLogo(284, 4, 30);

  _tft.setTextColor(COLOR_PRIMARY, COLOR_BG);
  _tft.setTextSize(1);
  _tft.setTextDatum(TL_DATUM);

  String headerText = "EDIT ";
  if (_activeField == FIELD_LABEL) headerText += "LABEL";
  else if (_activeField == FIELD_USERNAME) headerText += "USERNAME / EMAIL";
  else if (_activeField == FIELD_PASSWORD) headerText += "PASSWORD";
  _tft.drawString(headerText, 10, 6);

  _tft.fillRoundRect(10, 20, 266, 26, 3, COLOR_CARD);
  _tft.drawRoundRect(10, 20, 266, 26, 3, COLOR_PRIMARY);
  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_CARD);
  _tft.setTextSize(1);
  _tft.drawString(_keyboardBuffer + "_", 16, 28);

  const char* normalRows[3][10] = {
    {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"},
    {"a", "s", "d", "f", "g", "h", "j", "k", "l", "@"},
    {"z", "x", "c", "v", "b", "n", "m", ".", "_", "-"}
  };
  const char* shiftRows[3][10] = {
    {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"},
    {"A", "S", "D", "F", "G", "H", "J", "K", "L", "@"},
    {"Z", "X", "C", "V", "B", "N", "M", ".", "_", "!"}
  };
  const char* symbolRows[3][10] = {
    {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"},
    {"!", "#", "$", "%", "&", "*", "(", ")", "+", "="},
    {"?", "/", ":", ";", "<", ">", "[", "]", "{", "}"}
  };

  int startY = 52;
  int keyW = 28;
  int keyH = 34;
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

  int row4Y = startY + 3 * (keyH + gapY);
  Button btnMode(6, row4Y, 52, 34, _kbSymbols ? "ABC" : "123", COLOR_BTN_BG, COLOR_WARNING, COLOR_CARD_BORDER, 1);
  Button btnShift(62, row4Y, 48, 34, _kbShift ? "CAPS" : "shift", _kbShift ? COLOR_PRIMARY : COLOR_BTN_BG, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 1);
  Button btnSpace(114, row4Y, 82, 34, "SPACE", COLOR_CARD, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 1);
  Button btnBksp(200, row4Y, 48, 34, "<--", COLOR_DANGER, COLOR_TEXT_LIGHT, COLOR_CARD_BORDER, 1);
  Button btnDone(252, row4Y, 62, 34, "DONE", COLOR_SUCCESS, COLOR_TEXT_LIGHT, COLOR_TEXT_LIGHT, 1);

  btnMode.draw(_tft);
  btnShift.draw(_tft);
  btnSpace.draw(_tft);
  btnBksp.draw(_tft);
  btnDone.draw(_tft);
}

void UIManager::handleKeyboardTouch(int x, int y) {
  const char* normalRows[3][10] = {
    {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"},
    {"a", "s", "d", "f", "g", "h", "j", "k", "l", "@"},
    {"z", "x", "c", "v", "b", "n", "m", ".", "_", "-"}
  };
  const char* shiftRows[3][10] = {
    {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"},
    {"A", "S", "D", "F", "G", "H", "J", "K", "L", "@"},
    {"Z", "X", "C", "V", "B", "N", "M", ".", "_", "!"}
  };
  const char* symbolRows[3][10] = {
    {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"},
    {"!", "#", "$", "%", "&", "*", "(", ")", "+", "="},
    {"?", "/", ":", ";", "<", ">", "[", "]", "{", "}"}
  };

  int startY = 52;
  int keyW = 28;
  int keyH = 34;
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
        renderKeyboardModal();
        return;
      }
    }
  }

  int row4Y = startY + 3 * (keyH + gapY);
  Button btnMode(6, row4Y, 52, 34, "");
  Button btnShift(62, row4Y, 48, 34, "");
  Button btnSpace(114, row4Y, 82, 34, "");
  Button btnBksp(200, row4Y, 48, 34, "");
  Button btnDone(252, row4Y, 62, 34, "");

  if (btnMode.contains(x, y)) {
    _kbSymbols = !_kbSymbols;
    renderKeyboardModal();
    return;
  }
  if (btnShift.contains(x, y)) {
    _kbShift = !_kbShift;
    renderKeyboardModal();
    return;
  }
  if (btnSpace.contains(x, y)) {
    _keyboardBuffer += " ";
    renderKeyboardModal();
    return;
  }
  if (btnBksp.contains(x, y)) {
    if (_keyboardBuffer.length() > 0) {
      _keyboardBuffer.remove(_keyboardBuffer.length() - 1);
      renderKeyboardModal();
    }
    return;
  }
  if (btnDone.contains(x, y)) {
    if (_activeField == FIELD_LABEL) _inputLabel = _keyboardBuffer;
    else if (_activeField == FIELD_USERNAME) _inputUser = _keyboardBuffer;
    else if (_activeField == FIELD_PASSWORD) _inputPass = _keyboardBuffer;
    else if (_activeField == FIELD_URL) _inputUrl = _keyboardBuffer;

    _currentState = SCREEN_ADD_CREDENTIAL;
    renderAddCredentialScreen();
    return;
  }
}

void UIManager::handleTouch(int tx, int ty) {
  switch (_currentState) {
    case SCREEN_WELCOME:
      handleWelcomeTouch(tx, ty);
      break;
    case SCREEN_PIN_ENTRY:
      handlePinEntryTouch(tx, ty);
      break;
    case SCREEN_VAULT:
      handleVaultTouch(tx, ty);
      break;
    case SCREEN_ADD_CREDENTIAL:
      handleAddCredentialTouch(tx, ty);
      break;
    case SCREEN_KEYBOARD_MODAL:
      handleKeyboardTouch(tx, ty);
      break;
    case SCREEN_PHONE_SYNC:
      handlePhoneSyncTouch(tx, ty);
      break;
  }
}

void UIManager::receiveClipboardData(const String& field, const String& data) {
  if (field.equalsIgnoreCase("USERNAME") || field.equalsIgnoreCase("USER")) {
    _inputUser = data;
    showNotification("USER PASTED FROM PC", COLOR_SUCCESS);
  } else if (field.equalsIgnoreCase("PASSWORD") || field.equalsIgnoreCase("PASS")) {
    _inputPass = data;
    showNotification("PASS PASTED FROM PC", COLOR_SUCCESS);
  } else if (field.equalsIgnoreCase("LABEL")) {
    _inputLabel = data;
    showNotification("LABEL PASTED FROM PC", COLOR_SUCCESS);
  } else if (field.equalsIgnoreCase("URL")) {
    _inputUrl = data;
    showNotification("URL PASTED FROM PC", COLOR_SUCCESS);
  }
  _waitingSerialClipboard = false;
  if (_currentState == SCREEN_ADD_CREDENTIAL) {
    renderAddCredentialScreen();
  }
}

void UIManager::showPhoneSyncScreen() {
  _currentState = SCREEN_PHONE_SYNC;
  webPortal.begin();
  renderPhoneSyncScreen();
}

void UIManager::renderPhoneSyncScreen() {
  _tft.fillScreen(COLOR_BG);
  drawStaticLogo(282, 4, 26);

  _tft.setTextColor(COLOR_PRIMARY, COLOR_BG);
  _tft.setTextSize(2);
  _tft.setTextDatum(TL_DATUM);
  _tft.drawString("PHONE WI-FI SYNC", 8, 8);

  _tft.drawFastHLine(10, 32, 300, COLOR_CARD_BORDER);

  _tft.fillRoundRect(12, 40, 296, 134, 6, COLOR_CARD);
  _tft.drawRoundRect(12, 40, 296, 134, 6, COLOR_PRIMARY);

  _tft.setTextSize(1);
  _tft.setTextDatum(TL_DATUM);

  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_CARD);
  _tft.drawString("1. Connect Phone to Wi-Fi:", 20, 48);
  _tft.setTextColor(COLOR_PRIMARY, COLOR_CARD);
  _tft.setTextSize(2);
  _tft.drawString(WIFI_PORTAL_SSID, 20, 60);

  _tft.setTextSize(1);
  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_CARD);
  _tft.drawString("2. Wi-Fi Password:", 20, 84);
  _tft.setTextColor(COLOR_TEXT_LIGHT, COLOR_CARD);
  _tft.setTextSize(2);
  _tft.drawString(WIFI_PORTAL_PASS, 20, 96);

  _tft.setTextSize(1);
  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_CARD);
  _tft.drawString("3. Open Phone Browser to:", 20, 120);
  _tft.setTextColor(COLOR_SUCCESS, COLOR_CARD);
  _tft.setTextSize(2);
  _tft.drawString("http://192.168.4.1", 20, 132);

  // Client count
  _tft.setTextSize(1);
  _tft.setTextColor(COLOR_TEXT_MUTED, COLOR_BG);
  _tft.setTextDatum(MC_DATUM);
  String clientStatus = "Phones Connected: " + String(webPortal.getClientCount());
  _tft.drawString(clientStatus, 160, 184);

  // Exit button
  Button btnExit(20, 198, 280, 36, "EXIT & TURN OFF WI-FI", COLOR_DANGER, COLOR_TEXT_LIGHT, COLOR_TEXT_LIGHT, 1);
  btnExit.draw(_tft);
}

void UIManager::handlePhoneSyncTouch(int x, int y) {
  Button btnExit(20, 198, 280, 36, "EXIT & TURN OFF WI-FI");
  if (btnExit.contains(x, y)) {
    btnExit.draw(_tft, true);
    webPortal.stop();
    showNotification("WI-FI TURNED OFF", COLOR_SUCCESS);
    showVaultScreen(0);
    return;
  }
}
