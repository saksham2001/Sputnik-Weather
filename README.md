# Sputnik Weather

A USB-C desk weather station for [Sputnik Rev B.3](https://github.com/saksham2001/Sputnik) and the [Waveshare 1.9″ segment e-paper module (22689)](https://www.waveshare.com/product/displays/e-paper/epaper-3/1.9inch-segment-e-paper-module.htm). No battery.

![Front-mounted display showing a sample indoor air score of 68](renders/air.webp)

**Air** shows the indoor air quality index (IAQ) from Sputnik’s [Bosch BME688](https://www.bosch-sensortec.com/en/products/environmental-sensors/gas-sensors/bme688). Lower is better on the 0–500 scale. The front light is blue during calibration, then green (0–100), amber (101–150) or red (151–500).

| Room | Outside | Today’s high | Today’s low |
|:---:|:---:|:---:|:---:|
| ![22.6 °C, 46.8% humidity](renders/room.webp) | ![18.3 °C, US AQI 127](renders/outside.webp) | ![27 °C high, 65% peak precipitation probability](renders/high.webp) | ![14 °C low, 65% peak precipitation probability](renders/low.webp) |
| 46.8% humidity | US AQI 127 | 27 °C · 65% | 14 °C · 65% |

**H** and **L** show today’s high and low with the highest hourly chance of precipitation. **Outside** pairs the current temperature with US AQI. On this [fixed display](https://www.waveshare.com/wiki/1.9inch_Segment_e-Paper_Module_Manual#Segment_Code_Table), a small last digit without a decimal point is part of the whole score, as in 127 above. Dashes mean unavailable.

Pages rotate every three minutes. Air appears once the sensor calibrates. Hold the rear button for 1.5 seconds to pin a page or resume. Tap to toggle the light.

## Assembly

[STEP](enclosure/sputnik-weather.step) · [Six printable STLs](enclosure/) · [Side](renders/side.webp) · [Rear](renders/rear.webp) · [Exploded view](renders/exploded.webp) · [Pinout](https://github.com/saksham2001/Sputnik/blob/main/pcb/docs/pinout.md)

54 × 62 × 73 mm, tilted back 12°. The 9.6 mm upright takes a **headerless module up to 6.2 mm thick** including soldered leads. Fit checked in CAD only.

![Sputnik on its tray, vented deck and display](renders/assembly.webp)

| Waveshare | VCC | GND | SDA | SCL | RST | BUSY |
|---|---|---|---|---|---|---|
| Sputnik | 3V4 | GND | SDA | SCL | RST | DC |

1. Print one of each part in tough resin. Use optically clear resin for the lens. Tap the 1.65 mm pilots M2.
2. Mount Sputnik with USB facing back (two M2×4). For Wi-Fi, stick a 2.4 GHz U.FL antenna (up to 30 × 8 mm) inside the front wall, left of the light.
3. Fasten the upright from below (two M2×6). Remove both display headers and solder six leads (≤0.55 mm including insulation). Facing the screen, thread power and I²C down the right slot, RST and BUSY down the left.
4. Seat the module with its flex cable at the bottom. Use 0.2 mm double-sided tape on the inactive glass edges and bezel ledges.
5. Polish the light guide. Slide the round tip into the front hole and align the 45° face over D1. Attach the flat top to the deck with two small tabs of 0.2 mm tape. Keep the angled face bare and pass the wires underneath.
6. [Solder to Sputnik](renders/wiring.webp) using the LCD RST pad beside DC. Drop the button into the inverted deck and close the tray (four M2×6). Use a slim, straight USB-C plug.

## Firmware

Room and Air work offline. For outdoor readings and the local forecast, add `firmware/Weather/WeatherLocal.h` with your 2.4 GHz network and coordinates.

```cpp
constexpr char ssid[] = "Example";
constexpr char password[] = "change me";
constexpr float latitude = 40.71, longitude = -74.01;
```

Run [Arduino CLI](https://docs.arduino.cc/arduino-cli/installation/) from the repo root. Substitute your USB port for `PORT`. Dependencies install automatically.

```sh
arduino-cli board list
arduino-cli compile --upload -p PORT firmware/Weather
```

Set `fahrenheit` and `offsetC` in [Weather.ino](firmware/Weather/Weather.ino) before flashing. A positive offset subtracts measured case heating in °C.

Outdoor model data from [Open-Meteo](https://open-meteo.com/) and [CAMS ENSEMBLE](https://open-meteo.com/en/docs/air-quality-api).
