# Sputnik Weather

A USB-C desk weather station for [Sputnik Rev B.3](https://github.com/saksham2001/Sputnik) and the [Waveshare 1.9″ segment e-paper module (22689)](https://www.waveshare.com/product/displays/e-paper/epaper-3/1.9inch-segment-e-paper-module.htm). No battery.

![Room temperature of 22.6 °C and 46.8% relative humidity](renders/room.webp)

**Room** shows temperature and humidity (%). **Outside** shows temperature and US AQI (whole number). With Wi-Fi, the pages alternate every three minutes. Dashes mean unavailable.

The light tracks indoor air using the BME688’s gas sensor. Blue means calibrating. Green, amber and red correspond to Bosch IAQ scores of ≤100, 101–150 and >150.

Tap the orange button to toggle the light. Hold 1.5 seconds to pin a page or resume rotation.

| Outside · 18.3 °C, AQI 42 | 12° tilt | USB-C |
|:---:|:---:|:---:|
| ![Outdoor reading](renders/outside.webp) | ![Side vents and cable](renders/side.webp) | ![Rear engraving and USB-C](renders/rear.webp) |

## Assembly

[STEP](enclosure/sputnik-weather.step) · [Six printable STLs](enclosure/) · [Exploded view](renders/exploded.webp) · [Pinout](https://github.com/saksham2001/Sputnik/blob/main/pcb/docs/pinout.md)

54 × 74 × 73 mm overall. The 9.6 mm upright takes a **headerless module up to 6.2 mm thick**, including soldered leads. Fit checked in CAD only.

![Sputnik on its tray, vented deck and assembled display](renders/assembly.webp)

| Waveshare | VCC | GND | SDA | SCL | RST | BUSY |
|---|---|---|---|---|---|---|
| Sputnik | 3V4 | GND | SDA | SCL | RST | DC |

1. Print one of each part in tough resin. Use translucent resin for the lens. Tap the 1.65 mm holes M2.
2. Mount Sputnik with USB facing back (two M2×4). For Wi-Fi, fit a 35 × 8 mm U.FL antenna along the front wall.
3. Screw the upright to the deck from below (two M2×6). Remove both display headers. Solder by label with thin wire (≤0.55 mm including insulation). Route power and I²C down the right slot, RST and BUSY down the left.
4. Fit the display with its flex cable at the bottom. Use 0.2 mm double-sided tape on the inactive glass edges and bezel ledges.
5. Bond the lens flange over D1. Drop the button into the inverted deck and close the tray (four M2×6). Use a slim, straight USB-C plug.

## Firmware

For outdoor readings, add `firmware/Weather/WeatherLocal.h` with your 2.4 GHz network and coordinates. Omit for offline use.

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
