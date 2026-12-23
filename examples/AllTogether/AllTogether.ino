/*
  AllTogether - fields, lights and buttons in one sketch, without delay().

  - Every 10 s: sends 3 readings (fields 1-3) and 2 lights.
  - Every 2 s: reads the dashboard buttons. Button 1 drives a relay,
    and light 1 shows the relay state back on the dashboard.
*/
#include <IoTAlways.h>

const char *WIFI_NAME = "your-wifi";
const char *WIFI_PASS = "your-password";
const char *API_KEY   = "your-api-key";

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif
const int RELAY_PIN = LED_BUILTIN;
const unsigned long SEND_EVERY = 10000;
const unsigned long BUTTONS_EVERY = 2000;

IoTAlways iot(API_KEY);
unsigned long lastSend = 0, lastButtons = 0;
bool relayOn = false;

void onButton(uint8_t button, bool state) {
  if (button == 1) {
    relayOn = state;
    digitalWrite(RELAY_PIN, relayOn ? LOW : HIGH);   // active-low relay / LED
    Serial.println(relayOn ? "Relay ON" : "Relay OFF");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);
  iot.onButton(onButton);
  iot.connectWiFi(WIFI_NAME, WIFI_PASS);
}

void loop() {
  if (!iot.wifiConnected()) {
    iot.connectWiFi(WIFI_NAME, WIFI_PASS);   // reconnect after a WiFi drop
    return;
  }

  unsigned long now = millis();

  if (now - lastButtons >= BUTTONS_EVERY) {
    lastButtons = now;
    iot.readButtons();
  }

  if (now - lastSend >= SEND_EVERY) {
    lastSend = now;
    float volts = analogRead(A0) * (3.3 / 1023.0);
    iot.setField(1, volts);                      // field 1: voltage
    iot.setField(2, (long)(now / 1000));         // field 2: uptime in seconds
    iot.setField(3, (long)WiFi.RSSI());          // field 3: WiFi signal (dBm)
    iot.setLight(1, relayOn);                    // light 1: relay state
    iot.setLight(2, volts > 2.5);                // light 2: high voltage alarm
    int r = iot.send();
    Serial.print("Send: ");
    Serial.println(IoTAlways::errorText(r));
  }
}
