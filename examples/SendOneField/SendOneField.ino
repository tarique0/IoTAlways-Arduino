/*
  SendOneField - send one value to your IoTAlways dashboard every 15 seconds.

  1. Sign up free at https://iotalways.com and copy your API key from "Configure".
  2. Fill in your WiFi name, password and API key below.
  3. Upload to an ESP8266 (NodeMCU, Wemos D1) or ESP32 and open the dashboard.
*/
#include <IoTAlways.h>

const char *WIFI_NAME = "your-wifi";
const char *WIFI_PASS = "your-password";
const char *API_KEY   = "your-api-key";

IoTAlways iot(API_KEY);

void setup() {
  Serial.begin(115200);
  iot.connectWiFi(WIFI_NAME, WIFI_PASS);
}

void loop() {
  float value = analogRead(A0) * (3.3 / 1023.0);   // the voltage on pin A0

  int result = iot.sendField(1, value);            // field 1 on the dashboard
  Serial.print("Sent ");
  Serial.print(value);
  Serial.print(" V: ");
  Serial.println(IoTAlways::errorText(result));

  delay(15000);
}
