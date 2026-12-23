/*
  Thermostat_DHT - a heater or cooler thermostat you adjust from the dashboard.

  Wiring: DHT11/DHT22 data -> D4 (GPIO2 on ESP8266, GPIO4 on ESP32), relay IN -> D1 / GPIO5.

  Fields:   1 temperature (C), 2 humidity (%)
  Lights:   1 relay on, 2 sensor error
  Settings (Configure > Settings):
    1 "Set point"   unit C   Slider     min 5   max 35  step 0.5
    2 "Hysteresis"  unit C   Number box min 0.2 max 5   step 0.1
    3 "Mode"                 Drop-down  choices: Heat,Cool,Off
    4 "Send every"  unit s   Number box min 5   max 600
*/
#include <IoTAlways.h>
#include <DHT.h>

const char *WIFI_NAME = "your-wifi";
const char *WIFI_PASS = "your-password";
const char *API_KEY   = "your-api-key";

#if defined(ESP32)
const int DHT_PIN = 4, RELAY_PIN = 5;
#else
const int DHT_PIN = 2, RELAY_PIN = 5;   // D4, D1 on a NodeMCU
#endif
const bool RELAY_ACTIVE_LOW = true;

DHT dht(DHT_PIN, DHT11);                 // DHT22 for the white sensor
IoTAlways iot(API_KEY);
unsigned long lastRead = 0, lastSend = 0, lastSensor = 0;
float temp = NAN, hum = NAN;
bool relayOn = false;

void relay(bool on) {
  relayOn = on;
  digitalWrite(RELAY_PIN, (on ^ RELAY_ACTIVE_LOW) ? HIGH : LOW);
}

void control() {
  float target = iot.setting(1, 24);
  float band   = iot.setting(2, 0.5);
  long mode    = iot.settingInt(3, 2);   // 0 Heat, 1 Cool, 2 Off (choice order)
  if (isnan(temp) || mode == 2) { relay(false); return; }
  if (mode == 0) {                       // heating: on below, off above
    if (temp < target - band) relay(true);
    else if (temp > target + band) relay(false);
  } else {                               // cooling: on above, off below
    if (temp > target + band) relay(true);
    else if (temp < target - band) relay(false);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  relay(false);
  dht.begin();
  iot.connectWiFi(WIFI_NAME, WIFI_PASS);
}

void loop() {
  if (!iot.wifiConnected()) { relay(false); iot.connectWiFi(WIFI_NAME, WIFI_PASS); return; }
  unsigned long now = millis();

  if (now - lastSensor >= 2500) {
    lastSensor = now;
    temp = dht.readTemperature();
    hum = dht.readHumidity();
    control();
  }
  if (now - lastRead >= 3000) {
    lastRead = now;
    iot.readSettings();
    if (iot.settingChanged(1) || iot.settingChanged(3)) control();   // react at once
  }

  unsigned long every = (unsigned long)iot.settingInt(4, 15) * 1000UL;
  if (now - lastSend >= every) {
    lastSend = now;
    if (!isnan(temp)) iot.setField(1, temp, 1);
    if (!isnan(hum))  iot.setField(2, hum, 0);
    iot.setLight(1, relayOn);
    iot.setLight(2, isnan(temp));
    Serial.println(IoTAlways::errorText(iot.send()));   // also marks settings "Applied"
  }
}
