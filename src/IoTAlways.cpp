#include "IoTAlways.h"

#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <WiFiClientSecure.h>
  #define IOTALWAYS_HAS_WIFI 1
#elif defined(ESP32)
  #include <WiFi.h>
  #include <WiFiClientSecure.h>
  #define IOTALWAYS_HAS_WIFI 1
#endif

static void copyText(char *dst, const char *src, size_t size) {
  size_t i = 0;
  if (src) {
    for (; src[i] && i < size - 1; i++) dst[i] = src[i];
  }
  dst[i] = '\0';
}

static bool numberText(const String &s) {
  if (!s.length() || s.length() > 20) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s[i];
    if (!((c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.' || c == 'e' || c == 'E')) return false;
  }
  return true;
}

static void fillZeros(char *s, uint8_t n) {
  for (uint8_t i = 0; i < n; i++) s[i] = '0';
  s[n] = '\0';
}

#ifdef IOTALWAYS_HAS_WIFI
static Client *makeWiFiClient(bool https) {
  if (https) {
    WiFiClientSecure *c = new WiFiClientSecure();
    c->setInsecure();   // the data is encrypted; the certificate is not checked (saves memory and clock setup)
    return c;
  }
  return new WiFiClient();
}
#endif

IoTAlways::IoTAlways(const char *apiKey)
    : _port(443), _https(true), _timeout(10000), _client(nullptr), _ownClient(false),
      _debug(nullptr), _lightsSet(false), _btnRead(false), _cb(nullptr),
      _autoAck(true), _setCb(nullptr), _status(0) {
  for (uint8_t i = 0; i < IOTALWAYS_SETTINGS; i++) _setChanged[i] = false;
  copyText(_key, apiKey, sizeof(_key));
  copyText(_host, IOTALWAYS_DEFAULT_HOST, sizeof(_host));
  fillZeros(_lights, IOTALWAYS_CONTROLS);
  fillZeros(_btn, IOTALWAYS_CONTROLS);
  fillZeros(_btnPrev, IOTALWAYS_CONTROLS);
#ifdef IOTALWAYS_HAS_WIFI
  _client = makeWiFiClient(_https);
  _ownClient = true;
#endif
}

IoTAlways::IoTAlways(Client &client, const char *apiKey, bool https)
    : _port(https ? 443 : 80), _https(https), _timeout(10000), _client(&client), _ownClient(false),
      _debug(nullptr), _lightsSet(false), _btnRead(false), _cb(nullptr),
      _autoAck(true), _setCb(nullptr), _status(0) {
  for (uint8_t i = 0; i < IOTALWAYS_SETTINGS; i++) _setChanged[i] = false;
  copyText(_key, apiKey, sizeof(_key));
  copyText(_host, IOTALWAYS_DEFAULT_HOST, sizeof(_host));
  fillZeros(_lights, IOTALWAYS_CONTROLS);
  fillZeros(_btn, IOTALWAYS_CONTROLS);
  fillZeros(_btnPrev, IOTALWAYS_CONTROLS);
}

IoTAlways::~IoTAlways() {
  if (_ownClient) delete _client;
}

void IoTAlways::setServer(const char *host, uint16_t port, bool https) {
  copyText(_host, host, sizeof(_host));
  _port = port;
#ifdef IOTALWAYS_HAS_WIFI
  if (_ownClient && https != _https) {
    delete _client;
    _client = makeWiFiClient(https);
  }
#endif
  _https = https;
}

#ifdef IOTALWAYS_HAS_WIFI
bool IoTAlways::connectWiFi(const char *ssid, const char *password, uint32_t timeoutMs) {
  if (WiFi.status() == WL_CONNECTED) return true;
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  log(String("WiFi: connecting to ") + ssid);
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start > timeoutMs) {
      log("WiFi: could not connect");
      return false;
    }
    delay(250);
  }
  log(String("WiFi: connected, IP ") + WiFi.localIP().toString());
  return true;
}

bool IoTAlways::wifiConnected() { return WiFi.status() == WL_CONNECTED; }
#endif

// ---- fields -------------------------------------------------------------

bool IoTAlways::setField(uint8_t n, float value, uint8_t decimals) {
  return setField(n, (double)value, decimals);
}

bool IoTAlways::setField(uint8_t n, double value, uint8_t decimals) {
  if (!validField(n) || isnan(value) || isinf(value)) return false;
  _fields[n - 1] = String(value, (unsigned int)decimals);
  _fields[n - 1].trim();   // the core pads short numbers with spaces (" 3"), which breaks the URL
  return true;
}

bool IoTAlways::setField(uint8_t n, int value) { return setField(n, (long)value); }
bool IoTAlways::setField(uint8_t n, unsigned int value) { return setField(n, (unsigned long)value); }

bool IoTAlways::setField(uint8_t n, long value) {
  if (!validField(n)) return false;
  _fields[n - 1] = String(value);
  return true;
}

bool IoTAlways::setField(uint8_t n, unsigned long value) {
  if (!validField(n)) return false;
  _fields[n - 1] = String(value);
  return true;
}

bool IoTAlways::setField(uint8_t n, const char *number) {
  if (!validField(n) || !number || !*number) return false;
  // only digits, sign, dot and exponent, so nothing breaks the URL
  for (const char *p = number; *p; p++) {
    char c = *p;
    if (!((c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.' || c == 'e' || c == 'E')) return false;
  }
  _fields[n - 1] = number;
  return true;
}

void IoTAlways::clearFields() {
  for (uint8_t i = 0; i < IOTALWAYS_FIELDS; i++) _fields[i] = "";
}

// ---- lights -------------------------------------------------------------

bool IoTAlways::setLight(uint8_t n, bool on) {
  if (!validControl(n)) return false;
  _lights[n - 1] = on ? '1' : '0';
  _lightsSet = true;
  return true;
}

bool IoTAlways::setLights(const char *bits) {
  if (!bits) return false;
  for (uint8_t i = 0; i < IOTALWAYS_CONTROLS && bits[i]; i++) {
    if (bits[i] != '0' && bits[i] != '1') return false;
  }
  for (uint8_t i = 0; i < IOTALWAYS_CONTROLS; i++) {
    if (!bits[i]) break;
    _lights[i] = bits[i];
  }
  _lightsSet = true;
  return true;
}

// ---- send ---------------------------------------------------------------

int IoTAlways::send() {
  String path = "/post.php?api_key=";
  path += _key;
  bool any = false;
  for (uint8_t i = 0; i < IOTALWAYS_FIELDS; i++) {
    if (_fields[i].length()) {
      path += "&field";
      path += String(i + 1);
      path += "=";
      path += _fields[i];
      any = true;
    }
  }
  if (_lightsSet) {
    path += "&bits=";
    path += _lights;
    any = true;
  }
  bool acks = false;
  for (uint8_t i = 0; i < IOTALWAYS_SETTINGS; i++) if (_ack[i].length()) acks = true;
  if (!any && !acks) return _status = IOTALWAYS_ERR_NOTHING;
  addConfirms(path);

  int code = request(path);
  if (code == 200 && _reply.indexOf("rror") >= 0) code = 400;   // "Error: ..." from the server
  if (code == 200) {
    clearFields();
    _lightsSet = false;   // lights stay as they are on the server until you change them
    for (uint8_t i = 0; i < IOTALWAYS_SETTINGS; i++) _ack[i] = "";
  }
  return _status = code;
}

void IoTAlways::addConfirms(String &path) const {
  for (uint8_t i = 0; i < IOTALWAYS_SETTINGS; i++) {
    if (!_ack[i].length()) continue;
    path += "&set";
    path += String(i + 1);
    path += "=";
    path += _ack[i];
  }
}

int IoTAlways::confirmSettings() {
  bool acks = false;
  for (uint8_t i = 0; i < IOTALWAYS_SETTINGS; i++) if (_ack[i].length()) acks = true;
  if (!acks) return _status = IOTALWAYS_ERR_NOTHING;
  // send() would also post fields and lights that are waiting; this posts only confirmations.
  String path = "/post.php?api_key=";
  path += _key;
  addConfirms(path);
  int code = request(path);
  if (code == 200 && _reply.indexOf("rror") >= 0) code = 400;
  if (code == 200) for (uint8_t i = 0; i < IOTALWAYS_SETTINGS; i++) _ack[i] = "";
  return _status = code;
}

bool IoTAlways::confirmSetting(uint8_t n, float value, uint8_t decimals) {
  if (!validSetting(n) || isnan(value) || isinf(value)) return false;
  String v = String((double)value, (unsigned int)decimals);
  v.trim();   // no padding spaces in the URL
  // drop trailing zeros: 24.50 -> 24.5, 12.00 -> 12
  if (v.indexOf('.') >= 0) {
    while (v.endsWith("0")) v.remove(v.length() - 1);
    if (v.endsWith(".")) v.remove(v.length() - 1);
  }
  _ack[n - 1] = v;
  return true;
}

// ---- settings -------------------------------------------------------------

void IoTAlways::parseSettings(const String &list, bool first) {
  // "24;11.8;;2;..." -> one value per setting, empty when not set
  int from = 0;
  for (uint8_t i = 0; i < IOTALWAYS_SETTINGS; i++) {
    String v;
    if (from >= 0 && from <= (int)list.length()) {
      int sep = list.indexOf(';', from);
      v = sep < 0 ? list.substring(from) : list.substring(from, sep);
      from = sep < 0 ? -1 : sep + 1;
    }
    v.trim();
    if (!numberText(v)) v = "";
    _setChanged[i] = (v != _set[i]);
    _set[i] = v;
    if (v.length() && (_setChanged[i] || first)) {
      if (_autoAck) _ack[i] = v;   // tell the dashboard on the next send()
      if (_setCb) _setCb(i + 1, v.toFloat());
    }
  }
}

bool IoTAlways::hasSetting(uint8_t n) const {
  return validSetting(n) && _set[n - 1].length() > 0;
}

float IoTAlways::setting(uint8_t n, float fallback) const {
  return hasSetting(n) ? _set[n - 1].toFloat() : fallback;
}

long IoTAlways::settingInt(uint8_t n, long fallback) const {
  if (!hasSetting(n)) return fallback;
  float f = _set[n - 1].toFloat();
  return (long)(f < 0 ? f - 0.5f : f + 0.5f);
}

bool IoTAlways::settingChanged(uint8_t n) const {
  return validSetting(n) && _setChanged[n - 1];
}

int IoTAlways::sendField(uint8_t n, float value, uint8_t decimals) {
  if (!setField(n, value, decimals)) return _status = IOTALWAYS_ERR_NOTHING;
  return send();
}

// ---- buttons ------------------------------------------------------------

int IoTAlways::readButtons() {
  String path = "/get.php?api_key=";
  path += _key;
  path += "&settings=1";   // reply: "10100000;24;11.8;;..." (older servers send only the bits)
  int code = request(path);
  if (code != 200) return _status = code;

  String s = _reply;
  s.trim();
  String list;
  int semi = s.indexOf(';');
  if (semi >= 0) {
    list = s.substring(semi + 1);
    s = s.substring(0, semi);
  }
  if (s.length() < 1 || (s[0] != '0' && s[0] != '1')) {
    log("IoTAlways: unexpected reply: " + s);
    return _status = IOTALWAYS_ERR_REPLY;
  }
  memcpy(_btnPrev, _btn, sizeof(_btn));
  for (uint8_t i = 0; i < IOTALWAYS_CONTROLS; i++) {
    _btn[i] = (i < s.length() && s[i] == '1') ? '1' : '0';
  }
  bool first = !_btnRead;
  _btnRead = true;
  if (_cb) {
    for (uint8_t i = 0; i < IOTALWAYS_CONTROLS; i++) {
      // on the first read, report buttons that are on, so outputs start in the right state
      if (first ? _btn[i] == '1' : _btn[i] != _btnPrev[i]) _cb(i + 1, _btn[i] == '1');
    }
  }
  if (first) memcpy(_btnPrev, _btn, sizeof(_btn));
  if (semi >= 0) parseSettings(list, first);
  return _status = 200;
}

bool IoTAlways::button(uint8_t n) const {
  return validControl(n) && _btn[n - 1] == '1';
}

bool IoTAlways::buttonChanged(uint8_t n) const {
  return validControl(n) && _btn[n - 1] != _btnPrev[n - 1];
}

int IoTAlways::sync() {
  int a = send();
  int b = readButtons();
  if (a == IOTALWAYS_ERR_NOTHING) return b;
  if (a != 200) return a;
  return b;
}

// ---- HTTP ---------------------------------------------------------------

void IoTAlways::log(const String &s) {
  if (_debug) _debug->println(s);
}

int IoTAlways::request(const String &path) {
  _reply = "";
  if (!_client) return IOTALWAYS_ERR_NO_CLIENT;
#ifdef IOTALWAYS_HAS_WIFI
  if (_ownClient && WiFi.status() != WL_CONNECTED) {
    log("IoTAlways: WiFi is not connected");
    return IOTALWAYS_ERR_CONNECT;
  }
#endif
  log(String("IoTAlways: GET ") + (_https ? "https://" : "http://") + _host + path);

  if (!_client->connect(_host, _port)) {
    log("IoTAlways: could not connect to the server");
    return IOTALWAYS_ERR_CONNECT;
  }
  // HTTP/1.0 keeps the reply simple (no chunked transfer).
  _client->print(String("GET ") + path + " HTTP/1.0\r\n"
                 "Host: " + _host + "\r\n"
                 "User-Agent: IoTAlways-Arduino/" IOTALWAYS_VERSION "\r\n"
                 "Connection: close\r\n\r\n");

  uint32_t start = millis();
  String line;
  int code = 0;
  bool inBody = false;
  while (_client->connected() || _client->available()) {
    if (!_client->available()) {
      if (millis() - start > _timeout) {
        _client->stop();
        log("IoTAlways: timeout");
        return IOTALWAYS_ERR_TIMEOUT;
      }
      delay(5);
      continue;
    }
    char c = (char)_client->read();
    if (inBody) {
      if (_reply.length() < 512) _reply += c;
      continue;
    }
    if (c == '\n') {
      if (code == 0) {
        // "HTTP/1.1 200 OK"
        int sp = line.indexOf(' ');
        if (sp > 0) code = line.substring(sp + 1, sp + 4).toInt();
      }
      if (line.length() == 0 || line == "\r") inBody = true;
      line = "";
    } else if (c != '\r') {
      line += c;
    }
  }
  _client->stop();
  _reply.trim();
  log(String("IoTAlways: ") + code + " " + _reply);
  if (code == 0) return IOTALWAYS_ERR_REPLY;
  if (code == 301 || code == 302 || code == 307 || code == 308) {
    log("IoTAlways: the server redirected; try setServer(host, 443, true) for HTTPS");
  }
  return code;
}

const char *IoTAlways::errorText(int code) {
  switch (code) {
    case 200: return "OK";
    case IOTALWAYS_ERR_CONNECT: return "could not reach the server (check WiFi or network)";
    case IOTALWAYS_ERR_TIMEOUT: return "the server did not answer in time";
    case IOTALWAYS_ERR_NOTHING: return "nothing to send (set a field or light first)";
    case IOTALWAYS_ERR_NO_CLIENT: return "no network client (pass one to IoTAlways(client, key))";
    case IOTALWAYS_ERR_REPLY: return "the server reply could not be read";
    case 400: return "the server refused the data (check the API key and values)";
    default: return code >= 500 ? "server error" : "unexpected reply";
  }
}
