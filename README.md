# IoTAlways Arduino library

Send sensor values to the free [IoTAlways.com](https://iotalways.com) IoT cloud and control your device from its dashboard.

- **24 fields**: numbers such as temperature, voltage or a counter, shown live and on charts
- **8 lights**: on/off states (alarm, pump running, door open) shown as coloured lights
- **8 buttons**: switches you press on the dashboard, read by the device (on/off or push)

It works on **ESP8266** (NodeMCU, Wemos D1 mini) and **ESP32** over WiFi with HTTPS. Any other board works too through its own network client, for example Ethernet, SIM800 or SIM7600 with TinyGSM, or WiFiNINA.

## Install

- **Arduino IDE:** Sketch → Include Library → Manage Libraries… → search **IoTAlways** → Install.
- **Manual:** download this repository as a ZIP, then Sketch → Include Library → Add .ZIP Library…
- **PlatformIO:** `lib_deps = iotalways/IoTAlways`

## Quick start

```cpp
#include <IoTAlways.h>

IoTAlways iot("YOUR_API_KEY");             // from "Configure" on iotalways.com

void setup() {
  iot.connectWiFi("your-wifi", "your-password");
}

void loop() {
  iot.setField(1, 23.5);                   // field 1
  iot.setField(2, 61);                     // field 2
  iot.setLight(1, true);                   // light 1 on
  iot.send();                              // one request

  iot.readButtons();                       // dashboard buttons
  digitalWrite(LED_BUILTIN, iot.button(1) ? LOW : HIGH);
  delay(10000);
}
```

## Functions

| Function | What it does |
|---|---|
| `IoTAlways iot("KEY")` | ESP8266/ESP32: the library makes its own WiFi client (HTTPS) |
| `IoTAlways iot(client, "KEY", https)` | Any board: use your own `Client` (Ethernet, TinyGSM ...) |
| `connectWiFi(ssid, pass)` / `wifiConnected()` | Join WiFi (ESP only) |
| `setField(n, value [, decimals])` | Set field 1–24 (float, int, long or a number string) |
| `setLight(n, on)` / `setLights("10100000")` | Set light 1–8, or all 8 at once |
| `send()` | Send what you set. Returns `200` on success |
| `sendField(n, value)` | Set one field and send it straight away |
| `readButtons()` | Read the 8 dashboard buttons. Returns `200` on success |
| `button(n)` / `buttons()` | State of button n, or all as `"10000000"` |
| `buttonChanged(n)` | True if button n changed in the last read |
| `onButton(callback)` | `void cb(uint8_t button, bool state)`, called on every change |
| `sync()` | `send()` and then `readButtons()` |
| `readSettings()` | Same request as `readButtons()`: reads buttons and the 8 settings |
| `setting(n, fallback)` / `settingInt(n, fallback)` | Setting 1–8, or `fallback` when the dashboard has no value |
| `hasSetting(n)` / `settingChanged(n)` | Has a value / changed in the last read |
| `settingHour(n)` / `settingMinute(n)` | For time settings (sent as minutes after midnight, 07:30 = 450) |
| `onSetting(callback)` | `void cb(uint8_t setting, float value)`, called on every change |
| `confirmSetting(n, value)` | Report the value the device really uses |
| `autoConfirm(false)` | Stop the automatic confirmation in `send()` |
| `confirmSettings()` | Send only the waiting confirmations now |
| `setServer(host, port, https)` | For example `setServer("iotalways.com", 80, false)` for plain HTTP |
| `setDebug(Serial)` | Print every request and reply |
| `IoTAlways::errorText(code)` | Readable text for a result code |

Result codes: `200` OK · `400` refused (wrong API key or value) · `IOTALWAYS_ERR_CONNECT` · `IOTALWAYS_ERR_TIMEOUT` · `IOTALWAYS_ERR_NOTHING` · `IOTALWAYS_ERR_NO_CLIENT` · `IOTALWAYS_ERR_REPLY`.

## Examples

| Example | Shows |
|---|---|
| SendOneField | The smallest sketch: one value every 15 s |
| SendAllFields | All 24 fields in one request |
| Lights | On/off lights on the dashboard |
| Buttons | Switch an LED or relay from the dashboard |
| PushButton | Push buttons and the change callback |
| AllTogether | Fields, lights and buttons without `delay()`, with WiFi reconnect |
| DHT11_Weather | NodeMCU + DHT11 temperature and humidity |
| GSM_SIM800 | Any board over a SIM800 modem (TinyGSM) |
| Settings | Read a number and an on/off setting from the dashboard |
| Thermostat_DHT | Set point, hysteresis, Heat/Cool/Off mode and send interval from the dashboard |
| BatteryCutoff_ESP32 | Low-voltage disconnect with cut-off and reconnect limits, confirms what it really uses |
| TimerSchedule | Switch an output on at a dashboard time (NTP clock) for N minutes |

## Settings (dashboard to device)

Buttons are on/off. **Settings** are numbers you change on the dashboard: a set point, a
limit, a mode or a time. Switch them on in **Configure > Settings**, then:

```cpp
iot.readSettings();                    // every few seconds (also reads the buttons)
float target = iot.setting(1, 24.0);   // 24.0 until the dashboard has a value
long mode = iot.settingInt(3, 0);      // drop-down: 0 = first choice
iot.send();                            // also confirms: dashboard shows "Applied by device"
```

The device reads `get.php?api_key=KEY&settings=1`, which answers `10100000;24;11.8;;...`
(buttons, then settings 1–8, empty when not set) and confirms with `post.php?...&set1=24`.

## Good to know

- Send at most about once a second. Charts save one point every 10 seconds.
- Values you don't send keep their last value on the dashboard.
- A **push** button turns itself off after the device has read it once.
- HTTPS is on by default. The certificate is not checked, which saves memory and needs no clock setup.

## Python

There is also a Python package for Raspberry Pi and PCs: `pip install iotalways`. See [iotalways-python](https://github.com/iotalways/iotalways-python).

## License

MIT
