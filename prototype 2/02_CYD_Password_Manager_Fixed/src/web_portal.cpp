#include "web_portal.h"

WebPortalManager webPortal;

const char PORTAL_HTML[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>CYD Hardware Vault</title>
  <style>
    :root {
      --bg: #0d1117;
      --card: #161b22;
      --border: #30363d;
      --primary: #00f0ff;
      --success: #2ea043;
      --danger: #f85149;
      --text: #f0f6fc;
      --muted: #8b949e;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif; }
    body { background: var(--bg); color: var(--text); padding: 16px; min-height: 100vh; display: flex; flex-direction: column; align-items: center; }
    .container { width: 100%; max-width: 480px; }
    header { text-align: center; margin-bottom: 20px; padding: 10px 0; border-bottom: 1px solid var(--border); }
    header h1 { font-size: 20px; color: var(--primary); letter-spacing: 1px; display: flex; align-items: center; justify-content: center; gap: 8px; }
    header p { font-size: 12px; color: var(--muted); margin-top: 4px; }
    .card { background: var(--card); border: 1px solid var(--border); border-radius: 8px; padding: 16px; margin-bottom: 16px; }
    .card-title { font-size: 15px; font-weight: 600; margin-bottom: 12px; color: var(--text); display: flex; justify-content: space-between; align-items: center; }
    input { width: 100%; padding: 12px; background: #090d13; border: 1px solid var(--border); border-radius: 6px; color: var(--text); font-size: 15px; margin-bottom: 12px; }
    input:focus { outline: none; border-color: var(--primary); box-shadow: 0 0 8px rgba(0,240,255,0.25); }
    button { width: 100%; padding: 12px; border: none; border-radius: 6px; font-weight: 600; font-size: 14px; cursor: pointer; transition: 0.15s; }
    .btn-primary { background: var(--primary); color: #000; }
    .btn-primary:active { transform: scale(0.98); }
    .btn-success { background: var(--success); color: #fff; }
    .btn-danger { background: var(--danger); color: #fff; }
    .btn-sm { width: auto; padding: 6px 10px; font-size: 12px; border-radius: 4px; }
    .cred-item { background: #090d13; border: 1px solid var(--border); border-radius: 6px; padding: 12px; margin-bottom: 10px; }
    .cred-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 8px; }
    .cred-label { font-size: 16px; font-weight: 700; color: var(--primary); }
    .cred-url { font-size: 11px; color: var(--muted); text-decoration: none; word-break: break-all; }
    .cred-url:hover { text-decoration: underline; color: var(--primary); }
    .cred-row { display: flex; justify-content: space-between; align-items: center; background: #161b22; padding: 8px 10px; border-radius: 4px; margin-top: 6px; font-size: 13px; word-break: break-all; }
    .cred-row span { margin-right: 8px; }
    .cred-actions { display: flex; gap: 6px; margin-top: 8px; justify-content: flex-end; }
    .toast { position: fixed; bottom: 20px; left: 50%; transform: translateX(-50%); background: var(--primary); color: #000; padding: 10px 20px; border-radius: 20px; font-weight: 600; font-size: 13px; opacity: 0; transition: opacity 0.3s; pointer-events: none; z-index: 100; }
    .toast.show { opacity: 1; }
    .hidden { display: none !important; }
  </style>
</head>
<body>
  <div class="container">
    <header>
      <h1>&#128274; CYD HARDWARE VAULT</h1>
      <p>Wireless Mobile Sync &bull; ESP32 Local Portal</p>
    </header>

    <!-- PIN Screen -->
    <div id="authSection" class="card">
      <div class="card-title">Security Authentication</div>
      <p style="font-size: 13px; color: var(--muted); margin-bottom: 14px;">Enter your CYD Master PIN to access passwords:</p>
      <input type="password" id="pinInput" placeholder="Master PIN (e.g. 1234)" inputmode="numeric" autocomplete="off" autofocus>
      <button class="btn-primary" onclick="submitPin()">UNLOCK VAULT</button>
      <p id="authError" style="color: var(--danger); font-size: 13px; margin-top: 10px; display: none;">Invalid Master PIN!</p>
    </div>

    <!-- Vault Content (Hidden until PIN verified) -->
    <div id="vaultSection" class="hidden">
      <!-- Add Platform Card -->
      <div class="card">
        <div class="card-title">&#10133; Add New Platform / Account</div>
        <input type="text" id="addLabel" placeholder="Platform Name (e.g. Netflix, Canva)">
        <input type="text" id="addUser" placeholder="Username / Email">
        <input type="text" id="addPass" placeholder="Password">
        <input type="url" id="addUrl" placeholder="Website URL (e.g. https://netflix.com)">
        <button class="btn-success" onclick="addAccount()">&#128190; SAVE TO CYD VAULT</button>
      </div>

      <!-- Credential List -->
      <div class="card">
        <div class="card-title">
          <span>Saved Platforms (<span id="credCount">0</span>)</span>
          <button class="btn-primary btn-sm" onclick="loadVault()">&#8635; Refresh</button>
        </div>
        <div id="credList">Loading accounts...</div>
      </div>
    </div>
  </div>

  <div id="toast" class="toast">Copied to Clipboard!</div>

  <script>
    let authToken = '';

    function showToast(msg) {
      const t = document.getElementById('toast');
      t.innerText = msg;
      t.classList.add('show');
      setTimeout(() => t.classList.remove('show'), 2000);
    }

    async function copyText(text, label) {
      try {
        await navigator.clipboard.writeText(text);
        showToast(label + ' copied to phone!');
      } catch (err) {
        // Fallback for older browsers
        const ta = document.createElement('textarea');
        ta.value = text;
        document.body.appendChild(ta);
        ta.select();
        document.execCommand('copy');
        document.body.removeChild(ta);
        showToast(label + ' copied to phone!');
      }
    }

    async function submitPin() {
      const pin = document.getElementById('pinInput').value;
      const res = await fetch('/api/auth', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({ pin: pin })
      });
      const data = await res.json();
      if (data.success) {
        authToken = pin;
        document.getElementById('authSection').classList.add('hidden');
        document.getElementById('vaultSection').classList.remove('hidden');
        loadVault();
      } else {
        document.getElementById('authError').style.display = 'block';
      }
    }

    async function loadVault() {
      const res = await fetch('/api/credentials?token=' + encodeURIComponent(authToken));
      if (!res.ok) {
        showToast('Session expired');
        location.reload();
        return;
      }
      const list = await res.json();
      document.getElementById('credCount').innerText = list.length;
      const container = document.getElementById('credList');
      if (list.length === 0) {
        container.innerHTML = '<p style="color:var(--muted); font-size:13px; text-align:center;">No accounts saved yet.</p>';
        return;
      }
      let html = '';
      list.forEach((item, idx) => {
        html += `
          <div class="cred-item">
            <div class="cred-header">
              <span class="cred-label">${escapeHtml(item.label)}</span>
              ${item.url ? `<a class="cred-url" href="${escapeHtml(item.url)}" target="_blank">&#127760; Open Site</a>` : ''}
            </div>
            <div class="cred-row">
              <span>&#128100; ${escapeHtml(item.username)}</span>
              <button class="btn-primary btn-sm" onclick="copyText('${escapeJs(item.username)}', 'Username')">&#128203; Copy</button>
            </div>
            <div class="cred-row">
              <span id="pass-${idx}">••••••••</span>
              <div style="display:flex; gap:4px;">
                <button class="btn-primary btn-sm" style="background:#30363d; color:#fff;" onclick="togglePass(${idx}, '${escapeJs(item.password)}')">&#128065;</button>
                <button class="btn-success btn-sm" onclick="copyText('${escapeJs(item.password)}', 'Password')">&#128203; Copy</button>
              </div>
            </div>
            <div class="cred-actions">
              <button class="btn-danger btn-sm" onclick="deleteAccount(${idx}, '${escapeJs(item.label)}')">&#128465; Delete</button>
            </div>
          </div>
        `;
      });
      container.innerHTML = html;
    }

    function togglePass(idx, realPass) {
      const el = document.getElementById('pass-' + idx);
      if (el.innerText === '••••••••') {
        el.innerText = realPass;
      } else {
        el.innerText = '••••••••';
      }
    }

    async function addAccount() {
      const label = document.getElementById('addLabel').value.trim();
      const user = document.getElementById('addUser').value.trim();
      const pass = document.getElementById('addPass').value.trim();
      const url = document.getElementById('addUrl').value.trim();

      if (!label) {
        alert('Platform Name is required!');
        return;
      }

      const res = await fetch('/api/add', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({ token: authToken, label: label, username: user, password: pass, url: url })
      });
      const data = await res.json();
      if (data.success) {
        showToast('Saved to CYD Hardware Vault!');
        document.getElementById('addLabel').value = '';
        document.getElementById('addUser').value = '';
        document.getElementById('addPass').value = '';
        document.getElementById('addUrl').value = '';
        loadVault();
      } else {
        alert('Failed to save credential.');
      }
    }

    async function deleteAccount(index, label) {
      if (!confirm('Delete account "' + label + '" from CYD?')) return;
      const res = await fetch('/api/delete', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({ token: authToken, index: index })
      });
      const data = await res.json();
      if (data.success) {
        showToast('Deleted from CYD Vault');
        loadVault();
      }
    }

    function escapeHtml(str) {
      if (!str) return '';
      return str.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
    }
    function escapeJs(str) {
      if (!str) return '';
      return str.replace(/\\/g, '\\\\').replace(/'/g, "\\'").replace(/"/g, '\\"');
    }
  </script>
</body>
</html>
)rawhtml";

WebPortalManager::WebPortalManager() : _server(80), _active(false) {}

bool WebPortalManager::begin() {
  if (_active) return true;

  WiFi.mode(WIFI_AP);
  bool apOk = WiFi.softAP(WIFI_PORTAL_SSID, WIFI_PORTAL_PASS);
  if (!apOk) {
    Serial.println("[WebPortal] Failed to create Wi-Fi Access Point.");
    return false;
  }

  Serial.println("[WebPortal] Wi-Fi AP Started: " WIFI_PORTAL_SSID);
  Serial.print("[WebPortal] IP Address: ");
  Serial.println(WiFi.softAPIP());

  setupRoutes();
  _server.begin();
  _active = true;
  return true;
}

void WebPortalManager::stop() {
  if (!_active) return;
  _server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  _active = false;
  Serial.println("[WebPortal] Wi-Fi AP and Web Server stopped.");
}

void WebPortalManager::handleClient() {
  if (_active) {
    _server.handleClient();
  }
}

int WebPortalManager::getClientCount() const {
  if (!_active) return 0;
  return WiFi.softAPgetStationNum();
}

void WebPortalManager::setupRoutes() {
  _server.on("/", HTTP_GET, [this]() { handleRoot(); });
  _server.on("/api/auth", HTTP_POST, [this]() { handleAuth(); });
  _server.on("/api/credentials", HTTP_GET, [this]() { handleGetCredentials(); });
  _server.on("/api/add", HTTP_POST, [this]() { handleAddCredential(); });
  _server.on("/api/delete", HTTP_POST, [this]() { handleDeleteCredential(); });
}

void WebPortalManager::handleRoot() {
  _server.send(200, "text/html", PORTAL_HTML);
}

void WebPortalManager::handleAuth() {
  if (!_server.hasArg("plain")) {
    _server.send(400, "application/json", "{\"success\":false}");
    return;
  }
  DynamicJsonDocument doc(512);
  deserializeJson(doc, _server.arg("plain"));
  String pin = doc["pin"].as<String>();
  if (vault.authenticate(pin)) {
    _server.send(200, "application/json", "{\"success\":true}");
  } else {
    _server.send(401, "application/json", "{\"success\":false}");
  }
}

void WebPortalManager::handleGetCredentials() {
  String token = _server.arg("token");
  if (!vault.authenticate(token)) {
    _server.send(401, "application/json", "{\"error\":\"unauthorized\"}");
    return;
  }

  DynamicJsonDocument doc(8192);
  JsonArray arr = doc.to<JsonArray>();
  int count = vault.getCount();
  for (int i = 0; i < count; i++) {
    const Credential& cred = vault.getCredential(i);
    JsonObject obj = arr.createNestedObject();
    obj["id"] = cred.id;
    obj["label"] = cred.label;
    obj["username"] = cred.username;
    obj["password"] = cred.password;
    obj["url"] = cred.url;
  }
  String response;
  serializeJson(doc, response);
  _server.send(200, "application/json", response);
}

void WebPortalManager::handleAddCredential() {
  if (!_server.hasArg("plain")) {
    _server.send(400, "application/json", "{\"success\":false}");
    return;
  }
  DynamicJsonDocument doc(1024);
  deserializeJson(doc, _server.arg("plain"));
  String token = doc["token"].as<String>();
  if (!vault.authenticate(token)) {
    _server.send(401, "application/json", "{\"success\":false,\"error\":\"unauthorized\"}");
    return;
  }

  String label = doc["label"].as<String>();
  String user = doc["username"].as<String>();
  String pass = doc["password"].as<String>();
  String url = doc["url"].as<String>();

  vault.addCredential(label, user, pass, url);
  _server.send(200, "application/json", "{\"success\":true}");
}

void WebPortalManager::handleDeleteCredential() {
  if (!_server.hasArg("plain")) {
    _server.send(400, "application/json", "{\"success\":false}");
    return;
  }
  DynamicJsonDocument doc(512);
  deserializeJson(doc, _server.arg("plain"));
  String token = doc["token"].as<String>();
  if (!vault.authenticate(token)) {
    _server.send(401, "application/json", "{\"success\":false,\"error\":\"unauthorized\"}");
    return;
  }

  int index = doc["index"].as<int>();
  vault.deleteCredential(index);
  _server.send(200, "application/json", "{\"success\":true}");
}

