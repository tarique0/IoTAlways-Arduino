/*
  SendAllFields - send all 24 fields in one request.

  Switch the fields on in "Configure" on iotalways.com to see them on the dashboard.
  You can send any number of fields; the ones you don't set keep their last value.
*/
#include <IoTAlways.h>

const char *WIFI_NAME = "your-wifi";
const char *WIFI_PASS = "your-password";
const char *API_KEY   = "your-api-key";

IoTAlways iot(API_KEY);

void setup() {
  Serial.begin(115200);
  iot.setDebug(Serial);              // print each request and reply
  iot.connectWiFi(WIFI_NAME, WIFI_PASS);
}

void loop() {
  for (int n = 1; n <= 24; n++) {
    float demo = n * 10 + random(0, 100) / 10.0;   // replace with your own readings
    iot.setField(n, demo, 1);                      // 1 decimal place
  }
  iot.setField(24, (long)(millis() / 1000));       // whole numbers work too

  int result = iot.send();                         // one request for everything
  if (result != 200) {
    Serial.print("Send failed: ");
    Serial.println(IoTAlways::errorText(result));
  }
  delay(20000);
}
