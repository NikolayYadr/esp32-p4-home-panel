# 10.1″ Home Panel on ESP32-P4: ESPHome + LVGL, direct sensors, no cloud

A wall-mounted home panel that shows the time, weather, room temperatures,
24-hour graphs and a three-phase mains feed. Most sensors are read **directly
over HTTP**, without Home Assistant and without the cloud. HA is used only for
the things that cannot be pulled any other way, and those devices are local too.

Hardware: Guition JC8012P4A1C (ESP32-P4, 10.1″, 800×1280). Firmware: ESPHome + LVGL.

<p align="center">
  <img src="docs/images/panel.jpg" width="760" alt="10.1-inch ESP32-P4 home panel">
</p>

![ESPHome](https://img.shields.io/badge/ESPHome-2026.11.1-1f8a70?logo=esphome&logoColor=white)
![ESP32-P4](https://img.shields.io/badge/MCU-ESP32--P4-e7352c)
![LVGL](https://img.shields.io/badge/UI-LVGL%209-6a1b9a)
![Display](https://img.shields.io/badge/display-10.1%22%20800%C3%971280-2f7de1)
![Local first](https://img.shields.io/badge/cloud-not%20required-2fa36b)
![3-phase](https://img.shields.io/badge/mains-3--phase-e07a1f)
![License](https://img.shields.io/badge/license-MIT-green)

[Русская версия](README.md)

## Contents

- [Why](#1-why)
- [Hardware](#2-hardware)
- [Software](#3-software)
- [Architecture](#4-architecture)
- [The screen](#5-the-screen)
- [Sensors over HTTP](#6-sensors-over-http)
- [24-hour history](#7-24-hour-history)
- [Three-phase meter and Tuya Local](#8-three-phase-meter-and-tuya-local)
- [Bonus: Cyrillic on LCD 2004A](#9-bonus-cyrillic-on-lcd-2004a)
- [Project layout](#10-project-layout)
- [Build and flash](#11-build-and-flash)
- [Pitfalls](#12-pitfalls)
- [Next steps](#13-next-steps)
- [Links](#links)
- [License](#license)

---

## 1. Why

A panel that:

- always shows the essentials: time, weather, room temperatures;
- keeps working when Home Assistant reboots or the internet goes away;
- shows 24 hours of history, not just the current value;
- shows the real three-phase mains: voltage and power per phase;
- does not need the cloud for its sensors.

The result is local-first: sensors → panel directly; HA only for the difficult
devices.

---

## 2. Hardware

| Part | Model |
|---|---|
| Panel | Guition **JC8012P4A1C**, 10.1″, **800×1280**, MIPI-DSI |
| Display controller | **JD9365** |
| Touch | **GSL3680** (I2C) |
| MCU | **ESP32-P4** rev 1.3 (engineering sample) |
| Memory | 16 MB flash, 32 MB PSRAM |
| Wi-Fi/BT | via **ESP32-C6** co-processor (`esp_hosted`) |
| Power | 5 V / 2 A (otherwise the touch may not start) |

<p align="center">
  <img src="docs/images/hardware.jpg" width="620" alt="Guition JC8012P4A1C, rear side">
</p>

The panel is a bare LCD with touch and a driver board, no enclosure. For wall
mounting a frame is 3D-printed and a DIN rail or VESA mount is added.

---

## 3. Software

- **ESPHome 2026.11.1** (ESP-IDF 5.5.6)
- **LVGL 9.x** for the whole UI
- Custom components:
  - `gsl3680` — touch driver (not in ESPHome),
  - a local `mipi_dsi` copy with a PLL fix for the engineering P4.
- External sources:
  - **open-meteo.com** — weather without an API key,
  - **Tuya Local** — local access to the meter and Tuya devices,
  - **Home Assistant** — only for the chicken coop and difficult entities.

---

## 4. Architecture

```
                 ┌──────────────────────────────┐
                 │          Home panel          │
                 │  ESP32-P4 + ESPHome + LVGL   │
                 └──────────────┬───────────────┘
                                │
        HTTP (JSON)             │            HTTP (JSON)
   ┌────────────────────────────┼────────────────────────────┐
   │            │               │               │            │
 CO-1        CO-2            Sauna           Steam room  open-meteo
 Living      Bedroom         (BME280)        (DS18B20)   weather
   │            │               │               │
 ESP8266      ESP8266         ESP8266         ESP8266
 BME680       BME680          web_server      LCD 2004A
 MH-Z19       MH-Z19

                                │
                     Home Assistant (local)
                                │
                 ┌──────────────┴──────────────┐
                 │                             │
          Tuya Local (local)             chicken coop (Tuya)
          KWS-306WF T1 meter             temperature
          3 phases: U / I / P
```

Key idea: **the panel does not wait for HA**. If HA is down, rooms, weather,
clock and the three-phase feed keep working.

---

## 5. The screen

The main screen is 1280×800 with two columns.

<p align="center">
  <img src="docs/images/main-screen.jpg" width="900" alt="Panel main screen">
</p>

**Left (2/3):**

- flip clock and date;
- current weather: temperature, feels-like, humidity, wind;
- 3-day forecast.

Weather comes from open-meteo directly, no keys and no HA.

**Right (1/3):**

- **Mains** card — three-phase meter;
- **Home weather** card — rooms.

### Home weather

Five rows: **Living room, Bedroom, Sauna, Steam room, Chicken coop**, each with
a temperature.

Tap a row to open a **24-hour temperature graph**:

- line, grid, a degree scale on the left;
- min/max for the day in the title;
- close with the button or by tapping the backdrop.

### Mains

Three phase rows:

```
A   205 V        0.00 kW
B   207 V        2.53 kW
C   213 V        2.75 kW
```

- voltage **< 200 V or > 230 V** turns the digits red;
- power **> 10 kW** makes the value blink red (red/black every 0.5 s).

No taps — everything is visible at once.

<p align="center">
  <img src="docs/images/mains.jpg" width="420" alt="Mains card: voltage and power per phase">
</p>

---

## 6. Sensors over HTTP

Every ESP sensor has `web_server` enabled:

```yaml
web_server:
  port: 80
```

Then any sensor returns JSON by entity name:

```
GET http://co-1.local/sensor/BME680%20Temperature
{"id":"sensor/BME680 Temperature","value":27.66,"state":"27.7 °C"}
```

CO₂:

```
GET http://co-1.local/sensor/MH-Z19%20CO2%20Value
{"id":"sensor/MH-Z19 CO2 Value","value":400,"state":"400 ppm"}
```

The panel polls them every 15 seconds. Example from `packages/direct_sensors.yaml`:

```yaml
- http_request.get:
    url: "http://192.168.31.30/sensor/BME680%20Temperature"
    capture_response: true
    max_response_buffer_size: 1kB
    on_response:
      - lambda: |-
          json::parse_json(body, [](JsonObject root) -> bool {
            id(g_t_gost) = root["value"] | NAN;
            return true;
          });
    on_error:
      - lambda: id(g_t_gost) = NAN;
```

Pros:

- no HA in the chain;
- any language and any device can read a sensor;
- easy debugging in a browser.

Cons:

- polling instead of push;
- entity names are part of the URL;
- static IP or mDNS is required.

---

## 7. 24-hour history

The panel keeps its own history: 144 points, one per 10 minutes = 24 hours.

```yaml
- id: g_hist_gost
  type: std::vector<float>
  initial_value: "hist_from_array(HIST_GOST)"
```

Every 10 minutes:

```cpp
auto push = [](std::vector<float> &v, float x) {
  v.push_back(x);
  while (v.size() > HIST_LEN) v.erase(v.begin());
};
push(id(g_hist_gost), id(g_t_gost));
```

On the first boot the history is **seeded from HA** (it already has a day of
data), then the panel appends its own samples. The graph is drawn with an LVGL
`line`:

```cpp
lv_line_set_points(line, points, count);
```

Gaps (sensor offline) hold the previous value; leading gaps are skipped.

<p align="center">
  <img src="docs/images/graph.jpg" width="900" alt="24-hour temperature graph">
</p>

---

## 8. Three-phase meter and Tuya Local

The meter is a **KWS-306WF T1** (Tuya, 3 phases, up to 80 A). The official Tuya
cloud integration exposed only total energy and power, without phases.

Solution: **Tuya Local** (the `tuya_local` custom integration) plus the local key.

What it took:

1. Get the device local key. The easiest way is `tuya_sharing` (the same library
   HA uses) and a QR login under the Smart Life account. No IoT Cloud needed.
2. Add the device in Tuya Local: device id, IP, local key, protocol **3.5**.
3. Pick the device profile — `make-all/tuya-local` already has a YAML for
   `8afses1qqzgmof1w` (KWS-306WF).

Entities created:

- `sensor.kotel_fazy_napriazhenie_a/b/c` — voltage,
- `sensor.kotel_fazy_tekushchii_a/b/c` — current,
- `sensor.kotel_fazy_moshchnost_a/b/c` — power,
- energy, PF, frequency, temperature, relay and protections.

The panel reads them from HA (Tuya Local runs locally, the cloud is not involved).

The same approach was used for:

- **barrel** and **washing machine** three-phase breakers;
- **two underfloor heating** thermostats.

The cloud duplicates were disabled to avoid confusion.

> Local keys, Wi-Fi passwords and HA tokens never go into the repository — only
> into `secrets.yaml`.

---

## 9. Bonus: Cyrillic on LCD 2004A

A separate sensor in the steam room: ESP8266 + DS18B20 + LCD 2004A (PCF8574).

The stock HD44780 character table has no Cyrillic. The solution is **custom
characters in CGRAM**:

```yaml
display:
  - platform: lcd_pcf8574
    dimensions: 20x4
    address: 0x27
    user_characters:
      - position: 1
        data: [0x1F, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x00]  # П
      - position: 2
        data: [0x00, 0x00, 0x0E, 0x01, 0x0F, 0x11, 0x0F, 0x00]  # а
      - position: 3
        data: [0x00, 0x00, 0x1E, 0x11, 0x1E, 0x10, 0x10, 0x00]  # р
      - position: 4
        data: [0x00, 0x00, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x00]  # н
      - position: 5
        data: [0x00, 0x00, 0x0F, 0x11, 0x0F, 0x05, 0x09, 0x00]  # я
    lambda: |-
      it.print(0, 0, "\x01\x02\x03\x04\x02\x05");
      it.printf(0, 1, "T: %.1f C", id(temp).state);
```

The display shows “Парная” and the temperature.

---

## 10. Project layout

```
panel.yaml                 entry point: name, city, coordinates, timezone
packages/
  hardware.yaml            ESP32-P4, C6, PSRAM, LDO, I2C, touch, display, backlight
  core.yaml                Wi-Fi, API, OTA, logger, SNTP, HTTP client
  weather.yaml             open-meteo, JSON parsing, label updates
  ha_sensors.yaml          meter (3 phases) and chicken coop from HA
  direct_sensors.yaml      rooms over HTTP + 24 h history
  lvgl_theme.yaml          fonts, colors, styles
  lvgl_pages.yaml          screen layout, graph window
  graph.h                  graph drawing via lv_line
  history_seed.h           initial history from HA
components/gsl3680/        touch driver
build.ps1                  build wrapper (ESP-IDF in C:\idf)
```

---

## 11. Build and flash

The project lives in `C:\p4` and ESP-IDF in `C:\idf`: without long path support
Windows cannot unpack ESP-IDF's `esp_hosted` into a long path.

```powershell
cd C:\p4

# validate
.\build.ps1 config panel.yaml

# build
.\build.ps1 compile panel.yaml

# flash over USB (CH340, USB_UART)
.\build.ps1 upload panel.yaml --device COM8
```

`build.ps1` sets `ESPHOME_ESP_IDF_PREFIX=C:\idf`.

Over the air:

```powershell
.\build.ps1 upload panel.yaml --device 192.168.31.82
```

---

## 12. Pitfalls

- **Engineering P4 sample.** `engineering_sample: true` is required, otherwise
  `Illegal instruction` right after ROM.
- **Display.** This batch needs `model: JC8012P4A1-V2`; older revisions use
  `JC8012P4A1`.
- **Touch does not start.** Almost always power: use a direct USB port or 5 V / 2 A.
- **Boot loop `HS_MP: mempool create failed`.** Fixed with
  `CONFIG_ESP_HOSTED_USE_MEMPOOL: "n"`.
- **Long paths.** Only `C:\p4` + `C:\idf`.
- **OTA port** is 3232; web OTA needs a separate `ota: platform: web_server`.
- **Network.** The panel and the PC may end up in different Wi-Fi segments
  (mesh / AP isolation): the panel sees HA, the PC does not. Then flash over USB.

---

## 13. Next steps

- Move all important Tuya devices to local Tuya Local (done for the meter,
  barrel, washing machine and two underfloor thermostats).
- Add humidity/CO₂ to the room window.
- Back up configs and make the panel start automatically after a power loss.
- Add a clock screensaver.

---

## Links

- ESPHome — https://esphome.io
- LVGL — https://lvgl.io
- Tuya Local — https://github.com/make-all/tuya-local
- TinyTuya — https://github.com/jasonacox/tinytuya
- Guition JC8012P4A1C — 10.1″ 800×1280 MIPI-DSI panel

If you build one — start with `esphome config` and a single simple screen, then
add sensors one by one. A local panel is more reliable than it sounds, and very
satisfying when it just works.

---

## License

MIT. See [LICENSE](LICENSE).
