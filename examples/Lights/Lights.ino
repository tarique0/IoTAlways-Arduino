/*
  Lights - show on/off states (alarm, pump running, door open ...) as lights on the dashboard.

  Name the lights and pick their colours in "Configure" on iotalways.com.
  Light 1 follows the FLASH button on a NodeMCU (GPIO0), light 2 blinks.
*/
#include <IoTAlways.h>

const char *WIFI_NAME = "your-wifi";
const char *WIFI_PASS = "your-password";
const char *API_KEY   = "your-api-key";

const int INPUT_PIN = 0;   // NodeMCU FLASH button, pressed = LOW

IoTAlways iot(API_KEY);
bool blink = false;

void setup() {
  Serial.begin(115200);
  pinMode(INPUT_PIN, INPUT_PULLUP);
  iot.connectWiFi(WIFI_NAME, WIFI_PASS);
}

void loop() {
  blink = !blink;
  iot.setLight(1, digitalRead(INPUT_PIN) == LOW);
  iot.setLight(2, blink);
  // or all 8 at once: iot.setLights("10100000");

  Serial.println(IoTAlways::errorText(iot.send()));
  delay(5000);
}
