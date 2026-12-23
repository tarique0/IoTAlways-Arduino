/*
  IoTAlways - send data to https://iotalways.com and read your dashboard buttons.

  - Up to 24 fields (numbers) per project
  - 8 lights (on/off indicators shown on the dashboard)
  - 8 buttons (switches you press on the dashboard, read by the device)
  - 8 settings (numbers you set on the dashboard: set points, limits,
    modes, times; the device reads them and reports back what it uses)

  Works out of the box on ESP8266 and ESP32 over WiFi.
  Any other board works too if you pass it a network Client
  (Ethernet, SIM800/SIM7600 through TinyGSM, WiFiNINA ...).

  MIT License. https://iotalways.com
*/
#ifndef IOTALWAYS_H
#define IOTALWAYS_H

#include <Arduino.h>
#include <Client.h>
#if defined(ESP8266)
  #include <ESP8266WiFi.h>   // so sketches can use WiFi.RSSI() etc. directly
#elif defined(ESP32)
  #include <WiFi.h>
#endif

#define IOTALWAYS_VERSION "1.1.1"

#ifndef IOTALWAYS_FIELDS
#define IOTALWAYS_FIELDS 24
#endif
#ifndef IOTALWAYS_CONTROLS
#define IOTALWAYS_CONTROLS 8
#endif

#ifndef IOTALWAYS_SETTINGS
#define IOTALWAYS_SETTINGS 8
#endif

#define IOTALWAYS_DEFAULT_HOST "iotalways.com"

// Negative results from send() / readButtons()
#define IOTALWAYS_ERR_CONNECT   -1   // could not reach the server
#define IOTALWAYS_ERR_TIMEOUT   -2   // the server did not answer in time
#define IOTALWAYS_ERR_NOTHING   -3   // send() was called with no field or light set
#define IOTALWAYS_ERR_NO_CLIENT -4   // no network client (non-ESP board without a Client)
#define IOTALWAYS_ERR_REPLY     -5   // the reply could not be read

typedef void (*IoTAlwaysButtonCallback)(uint8_t button, bool state);
typedef void (*IoTAlwaysSettingCallback)(uint8_t setting, float value);

class IoTAlways {
public:
  // ESP8266 / ESP32: the library makes its own WiFi client.
  explicit IoTAlways(const char *apiKey);
  // Any board: pass your own connected network client (Ethernet, GSM ...).
  IoTAlways(Client &client, const char *apiKey, bool https = false);
  ~IoTAlways();

  // ---- setup ----------------------------------------------------------
  // Change the server, e.g. setServer("iotalways.com", 80, false) for plain HTTP.
  void setServer(const char *host, uint16_t port = 443, bool https = true);
  void setTimeout(uint16_t ms) { _timeout = ms; }
  // Print every request and reply to a Serial port, e.g. iot.setDebug(Serial).
  void setDebug(Stream &out) { _debug = &out; }

#if defined(ESP8266) || defined(ESP32)
  // Join a WiFi network. Returns true when connected.
  bool connectWiFi(const char *ssid, const char *password, uint32_t timeoutMs = 20000);
  bool wifiConnected();
#endif

  // ---- fields 1..24 -----------------------------------------------------
  // Values are kept until send() and then cleared.
  bool setField(uint8_t n, float value, uint8_t decimals = 2);
  bool setField(uint8_t n, double value, uint8_t decimals = 2);
  bool setField(uint8_t n, int value);
  bool setField(uint8_t n, long value);
  bool setField(uint8_t n, unsigned int value);
  bool setField(uint8_t n, unsigned long value);
  bool setField(uint8_t n, const char *number);   // already formatted, e.g. "12.345"
  void clearFields();

  // ---- lights 1..8 ------------------------------------------------------
  bool setLight(uint8_t n, bool on);
  // All 8 at once as a string, light 1 first: "10100000"
  bool setLights(const char *bits);

  // ---- send -------------------------------------------------------------
  // Sends the fields and lights you set. Returns 200 when the server saved
  // them, another HTTP code on a server error, or a negative IOTALWAYS_ERR_*.
  int send();
  // One field straight away.
  int sendField(uint8_t n, float value, uint8_t decimals = 2);

  // ---- buttons 1..8 -------------------------------------------------------
  // Reads the dashboard buttons. Returns 200 on success.
  int readButtons();
  bool button(uint8_t n) const;               // state from the last readButtons()
  bool buttonChanged(uint8_t n) const;        // changed in the last readButtons()
  const char *buttons() const { return _btn; } // "10100000"
  // Called once for each button that changed when readButtons() runs.
  void onButton(IoTAlwaysButtonCallback cb) { _cb = cb; }

  // ---- settings 1..8 (dashboard -> device) --------------------------------
  // readButtons() also reads the settings, so one request gets both.
  // readSettings() is the same call, for sketches that only use settings.
  int readSettings() { return readButtons(); }
  bool hasSetting(uint8_t n) const;                    // the dashboard has a value for it
  float setting(uint8_t n, float fallback = 0) const;  // value, or fallback when not set
  long settingInt(uint8_t n, long fallback = 0) const; // rounded, handy for drop-downs
  bool settingChanged(uint8_t n) const;                // changed in the last read
  // Time settings arrive as minutes after midnight (07:30 -> 450).
  uint8_t settingHour(uint8_t n) const { return (uint8_t)((settingInt(n) / 60) % 24); }
  uint8_t settingMinute(uint8_t n) const { return (uint8_t)(settingInt(n) % 60); }
  // Called once for each setting that changed when readButtons() runs
  // (and for every setting that has a value on the first read).
  void onSetting(IoTAlwaysSettingCallback cb) { _setCb = cb; }
  // By default the next send() tells the dashboard which values the device
  // now uses (it shows "Applied by device"). Turn it off to confirm yourself.
  void autoConfirm(bool on) { _autoAck = on; }
  // Report the value the device really uses, e.g. after clamping it.
  bool confirmSetting(uint8_t n, float value, uint8_t decimals = 2);
  // Send only the pending confirmations now. Returns 200, or ERR_NOTHING.
  int confirmSettings();

  // send() then readButtons(). Returns the worse of the two results.
  int sync();

  // ---- info ---------------------------------------------------------------
  const String &lastReply() const { return _reply; }
  int lastStatus() const { return _status; }
  static const char *errorText(int code);

private:
  int request(const String &path);
  void log(const String &s);
  bool validField(uint8_t n) const { return n >= 1 && n <= IOTALWAYS_FIELDS; }
  bool validControl(uint8_t n) const { return n >= 1 && n <= IOTALWAYS_CONTROLS; }
  bool validSetting(uint8_t n) const { return n >= 1 && n <= IOTALWAYS_SETTINGS; }
  void parseSettings(const String &list, bool first);
  void addConfirms(String &path) const;

  char _key[41];
  char _host[64];
  uint16_t _port;
  bool _https;
  uint16_t _timeout;
  Client *_client;
  bool _ownClient;
  Stream *_debug;

  String _fields[IOTALWAYS_FIELDS];
  char _lights[IOTALWAYS_CONTROLS + 1];
  bool _lightsSet;

  char _btn[IOTALWAYS_CONTROLS + 1];
  char _btnPrev[IOTALWAYS_CONTROLS + 1];
  bool _btnRead;
  IoTAlwaysButtonCallback _cb;

  String _set[IOTALWAYS_SETTINGS];      // "24.5", "" when not set
  bool _setChanged[IOTALWAYS_SETTINGS];
  String _ack[IOTALWAYS_SETTINGS];      // values to confirm on the next send
  bool _autoAck;
  IoTAlwaysSettingCallback _setCb;

  String _reply;
  int _status;
};

#endif
