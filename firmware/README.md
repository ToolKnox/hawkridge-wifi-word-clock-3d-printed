# WWClock firmware (Hawkridge adaptation)

Firmware for the 3D Printed WiFi Word Clock (Wemos D1 mini, ESP8266, 81 SK6812/WS2812B LEDs).
Firmware written/adapted by Hawkridge, not by the original designer; compile- and unit-tested, not yet run on a
physical build.

Based on WWClock by J den Uijl (Oehoe83), https://www.instructables.com/3D-Printed-WiFi-Word-Clock/ ,
Copyright (C) 2024 J den Uijl, GPL-3.0-or-later. This adaptation is also GPL-3.0-or-later (see `LICENSE`).

## What changed compared with the original sketch

| Change | Why |
|---|---|
| Time comes from NTP (`configTime` with a POSIX `TZ_STRING` and three NTP servers) | The original fetched the time from worldtimeapi.org, which no longer answers. Daylight saving now comes from the TZ string. |
| Setup portal and OTA refuse placeholder passwords or passwords under 8 characters | The original shipped a fixed default password. The WIFI word lights red and the serial monitor prints a warning. |
| Brightness capped at 64 (was 255) | All 81 LEDs at full white then draw about 1.8 A (estimate) instead of about 6.6 A, below 2 A on the 5 V supply. |
| Strip cleared before the first frame | The clock never starts with all LEDs white. |
| ArduinoJson and the HTTP client removed | Not needed with NTP. |

Unchanged: the 9 x 9 layouts and colours (`EN9x9.h`, `NL9x9.h`), the word logic (`EN.h`, `NL.h`), `showState()`, the
animations (still off by default), the WiFiManager captive portal (AP `WWClock`), ArduinoOTA, the `notime` indicator
after 6 hours without a time update, and the serial speed (74880 baud).

The clock shows the next five-minute step, as the original does: at 9:57 it shows "TEN" (o'clock), at 10:02 "FIVE
PAST TEN".

## Configure

Open `WWClock/EN9x9.h` (English front) or `WWClock/NL9x9.h` (Dutch front) and set:

- `TZ_STRING`: your time zone as a POSIX TZ string, for example `CET-1CEST,M3.5.0,M10.5.0/3` (Central Europe),
  `GMT0BST,M3.5.0/1,M10.5.0` (UK), `EST5EDT,M3.2.0,M11.1.0` (US Eastern), `PST8PDT,M3.2.0,M11.1.0` (US Pacific).
- `WMPSK` (setup portal password) and `OTAPSK` (over-the-air update password): your own, at least 8 characters.
- `STRIP_TYPE`: `NEO_GRBW` for SK6812 RGBW (default), `NEO_GRB` for WS2812B.

For the Dutch front, switch the two include lines between START USER INPUT and END USER INPUT in `WWClock.ino` to
`NL9x9.h` and `NL.h`.

## Build and flash

PlatformIO: `pio run -e d1_mini -t upload` in this folder.

Arduino IDE: open `WWClock/WWClock.ino`, install the ESP8266 board package and the libraries Adafruit NeoPixel and
WiFiManager (tzapu), select **LOLIN(WEMOS) D1 R2 & mini** and upload. Compiled with: ESP8266 Arduino
core 3.1.2 (PlatformIO `espressif8266@4.2.1`), Adafruit NeoPixel 1.12.3, WiFiManager 2.0.17.

## Tests

`make -C host-tests` runs the host unit tests (needs only g++ and make):

- every word mask spells the right letters on the EN and NL fronts,
- `setClock()` for all 1440 minutes of a day in EN and NL (hour roll-over at :30 in English, :15 in Dutch, midnight
  and noon),
- daylight-saving changes in Central European and US Eastern time via the TZ string,
- the brightness cap (a request of 255 gives 64) and the 2 A estimate,
- the password gate (the shipped placeholder is refused).

`ci/firmware.yml` is a GitHub Actions workflow that runs the host tests and compiles for `d1_mini`.

Not tested yet: a physical clock (time after power-up, a real DST change, LED current measurement).
