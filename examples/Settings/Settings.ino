/*
  Settings - read numbers you set on the dashboard (set points, limits, modes).

  On iotalways.com open Configure > Settings, switch on setting 1 and 2,
  for example:
    Setting 1  "Blink speed"  unit ms   Number box   min 100  max 5000
    Setting 2  "LED"                    On / off
  Type a value on the dashboard and press Set. Within 2 seconds the board
  uses it, and the dashboard shows "Applied by device".
*/
#include <IoTAlways.h>

const char *WIFI_NAME = "your-wifi";
const char *WIFI_PASS = "your-password";
const char *API_KEY   = "your-api-key";

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

IoTAlways iot(API_KEY);
unsigned long lastRead = 0, lastBlink = 0, lastSend = 0;
bool ledState = false;

// Called once for each setting that changed (and for all of them on the first read).
void onSetting(uint8_t n, float value) {
  Serial.print("Setting ");
  Serial.print(n);
  Serial.print(" = ");
  Serial.println(value);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  iot.onSetting(onSetting);
  iot.connectWiFi(WIFI_NAME, WIFI_PASS);
}

void loop() {
  if (!iot.wifiConnected()) { iot.connectWiFi(WIFI_NAME, WIFI_PASS); return; }
  unsigned long now = millis();

  if (now - lastRead >= 2000) {          // buttons and settings in one request
    lastRead = now;
    iot.readSettings();
  }

  long speed = iot.setting(1, 500);      // 500 ms until the dashboard has a value
  bool enabled = iot.setting(2, 1) == 1;
  if (enabled && now - lastBlink >= (unsigned long)speed) {
    lastBlink = now;
    ledState = !ledState;
    digitalWrite(LED_BUILTIN, ledState);
  }

  // send() also confirms the settings the board now uses
  if (now - lastSend >= 10000) {
    lastSend = now;
    iot.setField(1, (long)(now / 1000));  // field 1: uptime in seconds
    Serial.println(IoTAlways::errorText(iot.send()));
  }
}
