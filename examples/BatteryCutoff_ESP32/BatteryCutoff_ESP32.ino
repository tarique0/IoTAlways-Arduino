/*
  BatteryCutoff_ESP32 - low-voltage disconnect with limits set on the dashboard.

  Wiring: battery + -> 100k -> GPIO34 -> 22k -> GND (divider, up to ~18 V)
          load relay or MOSFET gate driver -> GPIO26

  Fields:   1 battery voltage
  Lights:   1 load connected, 2 low battery
  Settings (Configure > Settings):
    1 "Cut-off"     unit V  Slider     min 10.5 max 12.5 step 0.1
    2 "Reconnect"   unit V  Slider     min 11.5 max 13.5 step 0.1
    3 "Load"                On / off   (manual switch, 0 = off)
    4 "Calibrate"   unit %  Number box min 90 max 110 step 0.1

  The board confirms the limits it really uses. If Reconnect is not above
  Cut-off it uses Cut-off + 0.5 V and reports that value, so the dashboard
  shows "Waiting · device uses ..." to tell you.
*/
#include <IoTAlways.h>

const char *WIFI_NAME = "your-wifi";
const char *WIFI_PASS = "your-password";
const char *API_KEY   = "your-api-key";

const int SENSE_PIN = 34, LOAD_PIN = 26;
const float DIVIDER = (100.0 + 22.0) / 22.0;

IoTAlways iot(API_KEY);
unsigned long lastRead = 0, lastSend = 0;
bool loadOn = false;
float volts = 0;

float readBattery() {
  uint32_t mv = 0;
  for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(SENSE_PIN);
  float v = (mv / 16.0) / 1000.0 * DIVIDER;
  return v * iot.setting(4, 100) / 100.0;
}

void setup() {
  Serial.begin(115200);
  pinMode(LOAD_PIN, OUTPUT);
  digitalWrite(LOAD_PIN, LOW);
  iot.autoConfirm(false);                 // this sketch confirms the values itself
  iot.connectWiFi(WIFI_NAME, WIFI_PASS);
}

void loop() {
  unsigned long now = millis();
  volts = readBattery();

  float cut = iot.setting(1, 11.8);
  float back = iot.setting(2, 12.6);
  if (back < cut + 0.2) back = cut + 0.5;  // keep a gap so the load does not chatter
  bool manual = iot.setting(3, 1) == 1;

  if (!manual || volts < cut) loadOn = false;
  else if (volts > back) loadOn = true;
  digitalWrite(LOAD_PIN, loadOn ? HIGH : LOW);

  if (!iot.wifiConnected()) { iot.connectWiFi(WIFI_NAME, WIFI_PASS, 5000); return; }

  if (now - lastRead >= 2000) {
    lastRead = now;
    iot.readSettings();
    for (uint8_t n = 1; n <= 4; n++) {
      if (!iot.settingChanged(n)) continue;
      float used = iot.setting(n);
      if (n == 2) used = back;           // report the value really used
      iot.confirmSetting(n, used, 2);
    }
  }
  if (now - lastSend >= 10000) {
    lastSend = now;
    iot.setField(1, volts, 2);
    iot.setLight(1, loadOn);
    iot.setLight(2, volts < cut);
    Serial.println(IoTAlways::errorText(iot.send()));
  }
}
