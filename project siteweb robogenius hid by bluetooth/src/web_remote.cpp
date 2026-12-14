#include "web_remote.h"

WebRemoteManager webRemote;

const char REMOTE_HTML[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>CYD Bluetooth HID Remote</title>
  <style>
    :root {
      --bg: #0b0f19;
      --card: #151d2f;
      --border: #232f48;
      --primary: #00f0ff;
      --success: #00e676;
      --warning: #ff9100;
      --danger: #ff5252;
      --text: #f0f6fc;
      --muted: #8b98ad;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif; }
    body { background: var(--bg); color: var(--text); padding: 16px; min-height: 100vh; display: flex; flex-direction: column; align-items: center; }
    .container { width: 100%; max-width: 500px; }
    header { text-align: center; margin-bottom: 18px; padding-bottom: 12px; border-bottom: 1px solid var(--border); }
    header h1 { font-size: 20px; color: var(--primary); letter-spacing: 1px; }
    header p { font-size: 12px; color: var(--muted); margin-top: 4px; }
    .status-badge { display: inline-flex; align-items: center; gap: 6px; padding: 6px 12px; border-radius: 20px; font-size: 12px; font-weight: 700; margin-top: 10px; }
    .status-dot { width: 8px; height: 8px; border-radius: 50%; }
    .connected { background: rgba(0, 230, 118, 0.15); color: var(--success); border: 1px solid var(--success); }
    .connected .status-dot { background: var(--success); box-shadow: 0 0 6px var(--success); }
    .disconnected { background: rgba(255, 145, 0, 0.15); color: var(--warning); border: 1px solid var(--warning); }
    .disconnected .status-dot { background: var(--warning); }
    .card { background: var(--card); border: 1px solid var(--border); border-radius: 10px; padding: 16px; margin-bottom: 16px; }
    .card-title { font-size: 15px; font-weight: 700; margin-bottom: 12px; color: var(--text); display: flex; justify-content: space-between; }
    label { font-size: 12px; color: var(--muted); display: block; margin-bottom: 6px; }
    input, select { width: 100%; padding: 12px; background: #0b111e; border: 1px solid var(--border); border-radius: 6px; color: var(--text); font-size: 15px; margin-bottom: 12px; }
    input:focus, select:focus { outline: none; border-color: var(--primary); box-shadow: 0 0 8px rgba(0,240,255,0.3); }
    button { width: 100%; padding: 14px; border: none; border-radius: 8px; font-weight: 700; font-size: 15px; cursor: pointer; transition: 0.2s; }
    .btn-launch { background: linear-gradient(135deg, #00f0ff, #0077ff); color: #000; letter-spacing: 0.5px; }
    .btn-launch:active { transform: scale(0.98); }
    .btn-save { background: var(--success); color: #000; }
    .preset-grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; margin-bottom: 14px; }
    .btn-preset { padding: 8px 4px; background: #0b111e; border: 1px solid var(--border); border-radius: 6px; color: var(--text); font-size: 12px; font-weight: 600; cursor: pointer; }
    .btn-preset:hover { border-color: var(--primary); color: var(--primary); }
    .toast { position: fixed; bottom: 20px; left: 50%; transform: translateX(-50%); background: var(--primary); color: #000; padding: 10px 20px; border-radius: 20px; font-weight: 700; font-size: 13px; opacity: 0; transition: opacity 0.3s; pointer-events: none; }
    .toast.show { opacity: 1; }
  </style>
</head>
<body>
  <div class="container">
    <header>
      <h1>&#128250; CYD HID LINK LAUNCHER</h1>
      <p>Bluetooth HID + Wi-Fi Remote Controller</p>
      <div id="statusBadge" class="status-badge disconnected">
        <span class="status-dot"></span>
        <span id="statusText">Checking BLE...</span>
      </div>
    </header>

    <!-- Launch Card -->
    <div class="card">
      <div class="card-title">&#128640; Launch Link on PC (Full Screen)</div>
      
      <label>Quick Presets:</label>
      <div class="preset-grid">
        <button class="btn-preset" onclick="setPreset('https://www.youtube.com')">YouTube</button>
        <button class="btn-preset" onclick="setPreset('https://www.google.com')">Google</button>
        <button class="btn-preset" onclick="setPreset('https://www.twitch.tv')">Twitch</button>
        <button class="btn-preset" onclick="setPreset('https://www.netflix.com')">Netflix</button>
        <button class="btn-preset" onclick="setPreset('https://www.canva.com')">Canva</button>
        <button class="btn-preset" onclick="setPreset('https://github.com')">GitHub</button>
      </div>

      <label>Target URL to Open:</label>
      <input type="url" id="targetUrl" placeholder="https://..." value="https://www.youtube.com">
      
      <button class="btn-launch" onclick="launchUrl()">&#128640; LAUNCH ON PC (F11 FULL SCREEN)</button>
    </div>

    <!-- Settings Card -->
    <div class="card">
      <div class="card-title">&#9881; Device & Wireless Configuration</div>

      <label>Bluetooth Device Name:</label>
      <input type="text" id="bleName" placeholder="Bluetooth Name">

      <label>Wi-Fi Access Point Name (SSID):</label>
      <input type="text" id="wifiSsid" placeholder="Wi-Fi Name">

      <label>Wi-Fi Password (min 8 chars):</label>
      <input type="text" id="wifiPass" placeholder="Wi-Fi Password">

      <label>PC Keyboard Layout:</label>
      <select id="kbLayout">
        <option value="1">French (AZERTY)</option>
        <option value="0">English (QWERTY)</option>
      </select>

      <button class="btn-save" onclick="saveSettings()">&#128190; SAVE CONFIGURATION</button>
    </div>
  </div>

  <div id="toast" class="toast">Command Sent!</div>

  <script>
    function showToast(msg) {
      const t = document.getElementById('toast');
      t.innerText = msg;
      t.classList.add('show');
      setTimeout(() => t.classList.remove('show'), 2500);
    }

    function setPreset(url) {
      document.getElementById('targetUrl').value = url;
    }

    async function fetchStatus() {
      try {
        const res = await fetch('/api/status');
        const data = await res.json();
        const badge = document.getElementById('statusBadge');
        const text = document.getElementById('statusText');
        if (data.bleConnected) {
          badge.className = 'status-badge connected';
          text.innerText = 'Connected: ' + data.bleName;
        } else {
          badge.className = 'status-badge disconnected';
          text.innerText = 'Advertising: ' + data.bleName + ' (Pair on PC)';
        }
        if (!document.getElementById('bleName').value) {
          document.getElementById('bleName').value = data.bleName;
          document.getElementById('wifiSsid').value = data.wifiSsid;
          document.getElementById('wifiPass').value = data.wifiPass;
          document.getElementById('targetUrl').value = data.url;
          document.getElementById('kbLayout').value = data.layout;
        }
      } catch (err) {
        console.error(err);
      }
    }

    async function launchUrl() {
      const url = document.getElementById('targetUrl').value.trim();
      if (!url) {
        alert('Please enter a URL!');
        return;
      }
      showToast('Launching ' + url + ' in Full Screen on PC...');
      await fetch('/api/launch', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({ url: url })
      });
    }

    async function saveSettings() {
      const bleName = document.getElementById('bleName').value.trim();
      const wifiSsid = document.getElementById('wifiSsid').value.trim();
      const wifiPass = document.getElementById('wifiPass').value.trim();
      const layout = parseInt(document.getElementById('kbLayout').value);

      if (wifiPass.length < 8) {
        alert('Wi-Fi Password must be at least 8 characters!');
        return;
      }

      showToast('Saving settings & updating Bluetooth...');
      await fetch('/api/settings', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({
          bleName: bleName,
          wifiSsid: wifiSsid,
          wifiPass: wifiPass,
          layout: layout
        })
      });
      fetchStatus();
    }

    fetchStatus();
    setInterval(fetchStatus, 3000);
  </script>
</body>
</html>
)rawhtml";

WebRemoteManager::WebRemoteManager() : _server(80), _active(false) {}

bool WebRemoteManager::begin() {
  if (_active) return true;

  WiFi.mode(WIFI_AP);
  String ssid = settings.getWifiSsid();
  String pass = settings.getWifiPass();
  bool apOk = WiFi.softAP(ssid.c_str(), pass.c_str());
  if (!apOk) {
    Serial.println("[WebRemote] Failed to start SoftAP.");
    return false;
  }

  Serial.println("[WebRemote] Wi-Fi AP Started: " + ssid);
  Serial.print("[WebRemote] IP Address: ");
  Serial.println(WiFi.softAPIP());

  setupRoutes();
  _server.begin();
  _active = true;
  return true;
}

void WebRemoteManager::stop() {
  if (!_active) return;
  _server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  _active = false;
  Serial.println("[WebRemote] Stopped Wi-Fi AP & Web Server.");
}

void WebRemoteManager::handleClient() {
  if (_active) {
    _server.handleClient();
  }
}

int WebRemoteManager::getClientCount() const {
  if (!_active) return 0;
  return WiFi.softAPgetStationNum();
}

void WebRemoteManager::setupRoutes() {
  _server.on("/", HTTP_GET, [this]() { handleRoot(); });
  _server.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
  _server.on("/api/launch", HTTP_POST, [this]() { handleLaunch(); });
  _server.on("/api/settings", HTTP_POST, [this]() { handleSaveSettings(); });
}

void WebRemoteManager::handleRoot() {
  _server.send(200, "text/html", REMOTE_HTML);
}

void WebRemoteManager::handleStatus() {
  DynamicJsonDocument doc(512);
  doc["bleConnected"] = hidController.isConnected();
  doc["bleName"] = settings.getBleName();
  doc["wifiSsid"] = settings.getWifiSsid();
  doc["wifiPass"] = settings.getWifiPass();
  doc["url"] = settings.getUrl();
  doc["layout"] = (int)settings.getKeyboardLayout();

  String res;
  serializeJson(doc, res);
  _server.send(200, "application/json", res);
}

void WebRemoteManager::handleLaunch() {
  if (!_server.hasArg("plain")) {
    _server.send(400, "application/json", "{\"success\":false}");
    return;
  }
  DynamicJsonDocument doc(512);
  deserializeJson(doc, _server.arg("plain"));
  String url = doc["url"].as<String>();

  settings.setUrl(url);
  hidController.launchUrlFullScreen(url, settings.getKeyboardLayout());

  _server.send(200, "application/json", "{\"success\":true}");
}

void WebRemoteManager::handleSaveSettings() {
  if (!_server.hasArg("plain")) {
    _server.send(400, "application/json", "{\"success\":false}");
    return;
  }
  DynamicJsonDocument doc(512);
  deserializeJson(doc, _server.arg("plain"));

  String bleName = doc["bleName"].as<String>();
  String wifiSsid = doc["wifiSsid"].as<String>();
  String wifiPass = doc["wifiPass"].as<String>();
  int layout = doc["layout"].as<int>();

  bool renameBle = (bleName.length() > 0 && bleName != settings.getBleName());

  if (bleName.length() > 0) settings.setBleName(bleName);
  if (wifiSsid.length() > 0) settings.setWifiSsid(wifiSsid);
  if (wifiPass.length() >= 8) settings.setWifiPass(wifiPass);
  settings.setKeyboardLayout((KeyboardLayout)layout);

  if (renameBle) {
    hidController.restartBLE(bleName);
  }

  _server.send(200, "application/json", "{\"success\":true}");
}

