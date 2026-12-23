/*
  Buttons - switch a relay or LED from your IoTAlways dashboard.

  1. In "Configure", switch Button 1 on and give it a name such as "Lamp".
  2. Upload this sketch. Press the button on the dashboard: the LED follows it.
*/
#include <IoTAlways.h>

const char *WIFI_NAME = "your-wifi";
const char *WIFI_PASS = "your-password";
const char *API_KEY   = "your-api-key";

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif
const int RELAY_PIN = LED_BUILTIN;   // change to your relay pin
const bool ACTIVE_LOW = true;        // the NodeMCU LED and most relay boards switch on with LOW

IoTAlways iot(API_KEY);

void setOutput(bool on) {
  digitalWrite(RELAY_PIN, (on ^ ACTIVE_LOW) ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  setOutput(false);
  iot.connectWiFi(WIFI_NAME, WIFI_PASS);
}

void loop() {
  if (iot.readButtons() == 200) {
    setOutput(iot.button(1));
    Serial.print("Buttons: ");
    Serial.println(iot.buttons());     // e.g. "10000000"
  }
  delay(2000);                         // check every 2 seconds
}
