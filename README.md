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

[STEP](enclosure/sputnik-weather.step) · [1:1 drawing](enclosure/sputnik-weather.pdf) · [Six printable STLs](enclosure/) · [Side](renders/side.webp) · [Rear](renders/rear.webp) · [Exploded view](renders/exploded.webp) · [Pinout](https://github.com/saksham2001/Sputnik/blob/main/pcb/docs/pinout.md)

48 × 51 × 66 mm overall. The 7.65 mm base sits behind the screen, which leans back 12°. The display housing tapers from 7.45 mm at the ribbon connector through 6.65 mm at the center to 5.55 mm at the top.

**Before printing**, remove both Waveshare headers and clean the pads. Print the drawing at 100% and check its 50 mm scale. From the front glass, the limits are 3.2 mm to the back of the PCB, 4.7 mm over chips and soldered leads, and 5.5 mm at the closed ribbon connector. Fit checked in CAD only.

![Sputnik on its tray, vented deck and display](renders/assembly.webp)

| Waveshare | VCC | GND | SDA | SCL | RST | BUSY |
|---|---|---|---|---|---|---|
| Sputnik | 3V4 | GND | SDA | SCL | RST | DC |
| [Wire color](renders/wiring.webp) | Red | Black | Teal | Yellow | Blue | White |

1. Print one of each part in tough resin. Use clear resin for the light guide. Tap the 1.65 mm holes M2. Fasten the upright from inside the deck with two M2×4 pan heads.
2. Polish the guide and insert its round tip into the front hole. Fix its flat top to the deck with two small tabs of 0.2 mm tape. Leave the 45° face bare over D1.
3. Wire Sputnik with six leads (≤0.45 mm including insulation). Use the LCD RST pad beside DC. Facing the screen, route power and I²C under the guide and up the right slot. Route RST and BUSY up the left.
4. For Wi-Fi, connect a [Taoglas FXP75 U.FL antenna](https://www.taoglas.com/datasheets/FXP75.07.0045B.pdf). Loop the 45 mm cable along the left side and stick the antenna inside the front wall.
5. Invert the deck, drop in the button and seat Sputnik with USB-C facing back. Shim any play above the two PCB mounting holes (0.2 mm for a 1.6 mm board).
6. Solder the leads flat to the Waveshare pads. Dry-fit the display with the ribbon at the bottom. Check for pinched wires and keep solder under USB-C below 0.4 mm.
7. Close the tray with four M2×6 countersunk screws (90°, 3.8–4 mm heads). Two pass through the PCB. Test the button and display with a slim, straight USB-C plug. Secure the bezel with 0.15 mm double-sided tape on the inactive glass edges and bezel ledges.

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
