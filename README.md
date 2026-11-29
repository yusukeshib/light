# light

An electronics project that drives a WS2815 LED strip with a Seeed Studio
XIAO ESP32C3. The 17 × 7 LED panel works as a light that shows whether it is
raining in New York City. See "Current wiring" below.

## Rain-aware light

A background task connects to Wi-Fi and fetches the current weather from
[Open-Meteo](https://open-meteo.com/) (no API key) every 15 minutes, retrying
after 1 minute on failure. The animation loop never waits for the network.

- Raining (WMO codes 51-67, 80-82, 95-99: drizzle, rain, showers,
  thunderstorms): pure blue (#0000FF) drops fall over the solid color.
- Anything else (clear, cloudy, fog, snow): a solid color.

The background color is set as hue (0-360°), saturation (0-1), and
brightness (0-255) in `LightSettings` in `firmware/light/light_settings.h`
(defaults: hue 0°, saturation 0, brightness 16, a dim white). Brightness applies
only to the background; rain drops and the status LED use fixed dim levels.
They are plain runtime variables so a later smart-lighting feature can change
them. Rain drops simply replace the solid color where they are, so the light
gets slightly dimmer while it rains.

Until the first weather arrives, or if the last successful fetch is more than
3 hours old, all LEDs stay off. The top-right LED is a status indicator:
yellow during the first connection attempt, red while the latest Wi-Fi
connection or weather fetch has failed (it stays red during retries), and off
when the latest fetch succeeded.

### Wi-Fi setup

The XIAO ESP32C3 has no on-board antenna; attach the U.FL antenna first.
Only 2.4 GHz networks are supported. `.env` (committed) lists every setting
with example values; put the real values in `.env.local` (git-ignored), which
overrides `.env`. The build generates `firmware/light/secrets.h` (git-ignored)
from them. If `WIFI_SSID` is empty, the firmware builds in preview mode.

### Previewing

- On the panel: `make upload PREVIEW=1` alternates between the solid color
  and rain, 10 seconds each, without Wi-Fi.
- On the computer: `make preview-video` runs the same animation code on the
  host and writes `preview/weather.mp4` (one pixel per LED, scaled 5×; needs a
  C++ compiler and ffmpeg). Colors are shown before the global brightness.

## Development environment

macOS (Apple Silicon / Intel) or Linux x86_64. Requires Python 3.9 or later,
`make`, and an internet connection for the first download. The first ESP32
toolchain download needs several GB of free space and some time.

```sh
cd ~/projects/light
make setup
make doctor
make ports
make build
```

`make test` checks the logic that prevents selecting the wrong serial port
(no hardware needed).

`make setup` prepares the environment with the versions in
`toolchain.lock.json`.

| Component | Pinned version |
| --- | --- |
| Arduino CLI | 1.6.0 |
| Espressif Arduino ESP32 core | 3.3.13 |
| Adafruit NeoPixel | 1.15.6 |
| ArduinoJson | 7.4.3 |

The CLI is downloaded from the official release into `.arduino/bin/` after
SHA-256 verification. A Homebrew CLI is left untouched. The core, libraries,
and configuration are also isolated in `.arduino/` so they do not mix with a
regular Arduino IDE setup. The firmware uses Adafruit NeoPixel to drive the
strip and ArduinoJson to parse weather data. The partition scheme is
`min_spiffs` (1.9 MB app) because Wi-Fi and TLS do not fit comfortably in the
default 1.2 MB app partition.

## Uploading to the board

Connect the XIAO to the computer with a USB cable that supports data.
If the LED strip is connected, power the strip first (see "Current wiring").

```sh
make upload
make monitor
# Press Ctrl-C to stop the log
```

`make upload` always recompiles and overwrites the program on the connected
board. `make setup` and `make build` never upload.
The monitor shows Wi-Fi status, each weather fetch, scene changes, and a
heartbeat every 30 seconds. Earlier test programs are in the history: the D2
multimeter toggle (`ed74818`) and the rainbow (`8150770`).

The port is selected automatically when exactly one serial port has USB
VID/PID `303A:1001`. Other Espressif boards use the same ID, so connect only
the target XIAO. With several boards or a different port, specify it
explicitly.

```sh
make ports
make upload PORT=/dev/cu.usbmodem1101
make monitor PORT=/dev/cu.usbmodem1101
```

Port names depend on the computer and connection state. On Linux they are
usually like `/dev/ttyACM0`. Set up serial device permissions on Linux at the
OS level. USB CDC, CPU, flash, partition, and upload speed are pinned in the
`fqbn` of the lock file. With this core, USB CDC `default` means enabled.

## Reproducibility scope

Builds use the same sources, dependency versions, and board settings. Bitwise
identical binaries across different operating systems or absolute paths are
not guaranteed. Python, make, and the OS itself are not pinned, and the
official distribution servers must be reachable. When adding a library, also
list its dependencies in the lock file. When updating the core or the CLI,
change the versions and required hashes, rebuild `.arduino/`, and verify the
build. `make clean` deletes only `build/`.

## Current wiring (lighting test with USB power)

The XIAO is powered over USB, and the SN74AHCT125N is powered from the XIAO's
5V pin. The LED strip is powered directly from the 12V adapter; 12V never goes
through the breadboard.

| From | To |
| --- | --- |
| XIAO 5V | Breadboard + rail |
| XIAO GND | Breadboard − rail |
| XIAO D2 (GPIO4) | SN74AHCT125N pin 2 (1A) |
| SN74AHCT125N pin 14 (VCC) | + rail, with a 100nF capacitor between pin 14 and the − rail |
| SN74AHCT125N pin 7 (GND) | − rail |
| SN74AHCT125N pins 1, 4, 5, 9, 10, 12, 13 | − rail (enables 1OE and ties unused inputs) |
| SN74AHCT125N pin 3 (1Y) | Strip DI through a 330Ω resistor |
| Strip BI | − rail |
| Strip +12V / GND | DC connector + / − (22AWG) |
| DC connector − | Breadboard − rail (common ground as the signal reference) |

The strip is laid out in 7 zigzag rows: 17 LEDs per row × 7 rows = 119 LEDs
(confirmed by lighting). The four input wires are held in a solderless clip.
On the first attempt the strip did not light because of a poor DI contact;
reseating the wire fixed it. If the strip does not light, check the clip
contact first.
Power on in the order adapter → USB, and power off in the order USB → adapter.
Before raising the overall brightness, set a current limit and check that the
wires and connectors do not heat up.

## Hardware plan

- XIAO ESP32C3: move from USB power to an external 5V supply.
- WS2815: driven from a 12V supply, 2m long, 119 LEDs.
- SN74AHCT125N: converts the ESP32's 3.3V data signal to 5V.
- 12V → 5V converter: powers the XIAO and the level shifter.
- 1N5819: used in the XIAO's external 5V supply path.

Never connect 12V directly to the XIAO. LED supply current does not go through
the breadboard.

## References

- [Arduino CLI](https://docs.arduino.cc/arduino-cli/getting-started)
- [ESP32 Arduino core](https://github.com/espressif/arduino-esp32)
- [XIAO ESP32C3](https://wiki.seeedstudio.com/XIAO_ESP32C3_Getting_Started/)
- [Adafruit NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel)
