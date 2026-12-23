/*
  PushButton - react to a "push" button, for example to open a gate or reset a counter.

  In "Configure", set Button 2 to "Push". A push button turns itself off after
  the device has read it, so each press is handled once.
  The callback below is called only when a button changes.
*/
#include <IoTAlways.h>

const char *WIFI_NAME = "your-wifi";
const char *WIFI_PASS = "your-password";
const char *API_KEY   = "your-api-key";

IoTAlways iot(API_KEY);
unsigned long counter = 0;

void onButton(uint8_t button, bool state) {
  Serial.print("Button ");
  Serial.print(button);
  Serial.println(state ? " ON" : " OFF");

  if (button == 2 && state) {          // pressed on the dashboard
    counter = 0;
    Serial.println("Counter reset");
  }
}

void setup() {
  Serial.begin(115200);
  iot.onButton(onButton);
  iot.connectWiFi(WIFI_NAME, WIFI_PASS);
}

void loop() {
  counter++;
  iot.setField(1, counter);
  iot.sync();                          // send field 1, then read the buttons
  delay(3000);
}
