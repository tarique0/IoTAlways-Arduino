/*
  TimerSchedule - switch a pump or light on at a time you pick on the dashboard.

  Settings (Configure > Settings):
    1 "Start time"  Time (HH:MM)
    2 "Run for"     unit min   Number box  min 1 max 240
    3 "Timer"       On / off
  Light 1 shows when the output is on. The clock comes from the internet (NTP).
*/
#include <IoTAlways.h>
#include <time.h>

const char *WIFI_NAME = "your-wifi";
const char *WIFI_PASS = "your-password";
const char *API_KEY   = "your-api-key";
const long UTC_OFFSET = 5 * 3600;        // your time zone in seconds, e.g. Pakistan +5 h

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif
const int OUT_PIN = LED_BUILTIN;

IoTAlways iot(API_KEY);
unsigned long lastRead = 0, lastSend = 0;
bool outOn = false;

void setup() {
  Serial.begin(115200);
  pinMode(OUT_PIN, OUTPUT);
  iot.connectWiFi(WIFI_NAME, WIFI_PASS);
  configTime(UTC_OFFSET, 0, "pool.ntp.org", "time.nist.gov");
}

void loop() {
  if (!iot.wifiConnected()) { iot.connectWiFi(WIFI_NAME, WIFI_PASS); return; }
  unsigned long now = millis();
  if (now - lastRead >= 5000) {
    lastRead = now;
    iot.readSettings();
  }

  time_t t = time(nullptr);
  struct tm *lt = localtime(&t);
  bool clockOk = t > 1700000000;          // NTP has answered
  int nowMin = lt->tm_hour * 60 + lt->tm_min;
  int start = iot.settingInt(1, 18 * 60); // minutes after midnight, 18:00 until set
  int len = iot.settingInt(2, 30);
  bool enabled = iot.setting(3, 0) == 1;
  int end = (start + len) % 1440;
  bool inWindow = start <= end ? (nowMin >= start && nowMin < end) : (nowMin >= start || nowMin < end);
  outOn = clockOk && enabled && inWindow;
  digitalWrite(OUT_PIN, outOn ? HIGH : LOW);

  if (now - lastSend >= 15000) {
    lastSend = now;
    Serial.printf("Now %02d:%02d, start %02d:%02d for %d min, %s\n", lt->tm_hour, lt->tm_min,
                  iot.settingHour(1), iot.settingMinute(1), len, outOn ? "ON" : "off");
    iot.setLight(1, outOn);
    iot.setField(1, (long)nowMin);       // field 1: device clock, minutes after midnight
    iot.send();
  }
}
