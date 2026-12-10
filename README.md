# 3D Printed WiFi Word Clock, ESP8266 and 81 LEDs

![The finished word clock with its letters lit](images/cover.jpg)

A 200 x 200 mm word clock that spells out the time in words. Nine strips of nine addressable LEDs light the letters of a printed front, a divider keeps each letter crisp, and a Wemos D1 mini takes the time from your Wi-Fi network and adjusts for daylight saving time. Wi-Fi is set up from your phone through a captive portal, and new code can be sent over the air. The total print is about 8 hours on a 21 x 21 cm bed.

Remix of [3D Printed WiFi Word Clock](https://www.instructables.com/3D-Printed-WiFi-Word-Clock/) by Oehoe83 (J den Uijl), updated/refurbished for modern use. Print files unchanged.

Firmware adapted by Hawkridge, not by the original designer; compile- and unit-tested, not yet run on a physical build.

## Install and build guide

Everything the guide refers to is in this repository: the adapted firmware in `firmware/` (open `firmware/WWClock/WWClock.ino`, or build with PlatformIO in `firmware/`), and the six print files in `print-files/`. The original sketch and the author's photos are kept in `source/upstream/` for reference; use the firmware in `firmware/` to build the clock.

A 200 x 200 x 16 mm word clock. Nine strips of nine addressable LEDs light the letters of a printed front, a divider
keeps every letter sharp, and a Wemos D1 mini takes the time from your Wi-Fi network. Print time is about 8 hours on a
21 x 21 cm bed.

Design and code: 3D Printed WiFi Word Clock by Oehoe83 (J den Uijl), GPL —
https://www.instructables.com/3D-Printed-WiFi-Word-Clock/

Firmware written/adapted by Hawkridge, not by the original designer; compile- and unit-tested, not yet run on a
physical build. It takes the time from NTP servers, because the web time service the original sketch used no longer
answers.

### What you need

- Wemos D1 mini (ESP8266, USB-C version) with its pin headers.
- SK6812 RGBW LED strip, 5 V, 60 LEDs per metre, 10 mm wide, without silicone coating. You need 81 LEDs (1.35 m).
- A 4-channel 3.3 V to 5 V logic level converter (BSS138 type).
- A 5 V USB-C power supply, at least 2 A.
- A 170-hole mini breadboard and male-male jumper wires.
- Solid-core hookup wire in three colours (5 V, ground, data).
- 4 x M3 x 10 mm screws and 4 x M3 nuts.
- Solder, heat-shrink tubing, about 250 g of dark PLA, and a sheet of thin white paper as light diffuser.
- Tools: soldering iron, wire stripper, scissors, screwdriver, small file; a multimeter helps.

### 1. Load the firmware first

Use the firmware in the `firmware/` folder of the GitHub repo (not the sketch from the original article, which can no
longer get the time).

1. Install the Arduino IDE, the ESP8266 board package and the libraries **Adafruit NeoPixel** and **WiFiManager** (by
   tzapu). Select the board **LOLIN(WEMOS) D1 R2 & mini**. (With PlatformIO, run `pio run -e d1_mini -t upload` in the
   `firmware` folder instead; the library versions are pinned there.)
2. Open `firmware/WWClock/WWClock.ino`. Keep all `.h` files in the same `WWClock` folder.
3. Open the clock configuration file for your language (`EN9x9.h` for English, `NL9x9.h` for Dutch) and set:
   - `TZ_STRING`: your time zone as a POSIX TZ string, which also carries the daylight-saving rule. Examples:
     `CET-1CEST,M3.5.0,M10.5.0/3` (Central Europe, the default), `GMT0BST,M3.5.0/1,M10.5.0` (UK),
     `EST5EDT,M3.2.0,M11.1.0` (US Eastern), `CST6CDT,M3.2.0,M11.1.0` (US Central), `PST8PDT,M3.2.0,M11.1.0`
     (US Pacific), `MST7` (Arizona). The file links a full table of zones.
   - `STRIP_TYPE`: `NEO_GRBW` for SK6812 RGBW (default), `NEO_GRB` if you used a WS2812B strip.
   - `WMPSK` (Wi-Fi setup password) and `OTAPSK` (over-the-air update password): your own passwords of at least 8
     characters. The files ship with a placeholder. While a password is still the placeholder or too short, the
     clock does not open its setup network (or OTA), lights the word **WIFI** in red and prints a warning on the
     serial monitor (74880 baud).
   - Leave `brightness` at 64 or lower. The firmware caps any higher value at 64, so all LEDs together stay under 2 A.
4. In `WWClock.ino` make sure the include lines between START USER INPUT and END USER INPUT match your language
   (`EN9x9.h` + `EN.h`, or `NL9x9.h` + `NL.h`).
5. Connect the D1 mini by USB and upload. When the word **WIFI** lights up later (not red), the firmware is running.

### 2. Print the parts

| Part | File | Notes |
|---|---|---|
| Back | `wwclock_part_1_back.stl` | Print first, so you can wire the LEDs while the rest prints. Use 0.2 mm layers between 1.8 and 3.6 mm height for the small wire holes. |
| Divider | `wwclock_part_2_divider.stl` | |
| Front | `wwclock_part_3.1_front_EN.stl` (or `wwclock_part_3.2_front_NL.stl`) | 0.15 mm first layer. Add a pause at 10.55 mm and drop four M3 nuts into the pockets. |
| Controller case bottom and top | `wwclock_part_4_electronics_bottom.stl`, `wwclock_part_5_electronics_top.stl` | Supports touching the build plate only. |

The original was printed in PLA with a 0.6 mm nozzle at 0.4 mm layers; with a 0.4 mm nozzle use 0.2 mm layers.
A dark filament keeps the unlit letters invisible.

### 3. Build the LED matrix

1. Cut the strip into nine pieces of nine LEDs, cutting only on the marked copper pads.
2. Stick the pieces into the back plate. Start with the data input (Din) at the **bottom right** and alternate the
   direction on every row, so each row's data output (DO) sits next to the next row's Din.
3. Cut short wires to link the rows: +5 V to +5 V, GND to GND, and DO to the Din of the row above. Keep the iron away
   from the plastic.
4. Solder three 20 cm leads (+5 V, GND, data) to the input of the bottom row, and solder a jumper-wire end to each
   lead so it plugs into the breadboard. Cover the joints with heat-shrink.

### 4. Wire the electronics

On the breadboard, in the controller case bottom:

| From | To |
|---|---|
| D1 mini **3V3** | level converter **LV** |
| D1 mini **5V** | level converter **HV** |
| D1 mini **G** | level converter **GND** (both sides) |
| D1 mini **D5** (GPIO14) | level converter **LV3** |
| level converter **HV3** | LED data lead |
| LED +5 V lead | level converter **HV** row (5 V) |
| LED GND lead | GND row |

Put the converter in with its HV side facing the LED leads. Stick the breadboard into the case bottom.

### 5. Assemble

1. Cut the diffuser paper to 16 x 16 cm and tape it inside the front, keeping tape off the letters.
2. Drop the divider into the LED area, flush with the walls of the back.
3. Lay the front over the back without pinching wires, turn the clock over and fit the four M3 screws.
4. Plug the LED leads into the breadboard and push the electronics case into the back. File the tabs lightly if it is
   tight.

### 6. Wi-Fi setup

1. Power the clock from the USB-C supply. It opens a Wi-Fi network called **WWClock**.
2. Join it with the password you set as `WMPSK` (accept "no internet"), browse to `http://192.168.4.1` and enter your
   home Wi-Fi in the WiFiManager page.
3. The clock restarts, joins your network, asks the NTP time servers (`pool.ntp.org`, `time.nist.gov`,
   `time.google.com`) for the time and shows it. Your network must allow NTP (UDP port 123), which home routers
   normally do. Close the electronics case with its top.

The clock shows the next five-minute step, as the original does: at 9:57 it lights TEN, at 10:02 FIVE PAST TEN.

Later code changes can be sent over Wi-Fi: in the Arduino IDE pick the clock under **Tools > Port > Network ports**
and use your `OTAPSK` password.

### Power and safety

The firmware clears the LEDs at power-up and caps the brightness at 64 of 255. By the firmware's estimate, all 81
LEDs at full white then draw about 1.8 A (about 6.6 A without the cap); normal word display draws much less. The
original sketch warned of about 2 A with animations. Animations are off by default. Use a 5 V USB-C supply of at
least 2 A (3 A gives margin) and do not raise the cap in `wordclock_core.h`: the D1 mini USB port feeds the strip
in this wiring. The current figures are estimates from LED datasheet values, not a measurement on a built clock.

### Troubleshooting

- **Nothing lights:** check the data direction (Din at bottom right), the level converter orientation and `D5`.
- **Wrong colours or flicker:** set `STRIP_TYPE` to match your strip.
- **One row dark:** a link between rows is broken; check +5 V, GND and DO-Din at that row.
- **WIFI in red, no setup network:** `WMPSK` is still the placeholder or shorter than 8 characters; set your own
  password and upload again.
- **WIFI shown, no time:** the clock has no time yet. It needs your Wi-Fi and NTP (UDP port 123) to the internet.
- **Time off by whole hours:** `TZ_STRING` does not match your time zone.
- **Bottom-right letter lit:** no time update for 6 hours (red: Wi-Fi down; blue: Wi-Fi up but no NTP answer).
- **Case will not slide in:** file the protrusions slightly.

## Bill of Material and build guide (PDF)

- **Bill of Material (web page):** [open in the browser](https://toolknox.github.io/hawkridge-wifi-word-clock-3d-printed/bill-of-material.html) - click straight through to each part.
- More Hawkridge builds: [browse every project with its parts list](https://toolknox.github.io/?utm_source=github&utm_medium=readme&utm_campaign=wifi-word-clock-3d-printed)
- [Bill of Material (PDF)](docs/3D%20Printed%20WiFi%20Word%20Clock%2C%20ESP8266%20and%2081%20LEDs%20-%20remix%20-%20Bill%20of%20Material.pdf) - every part to buy, with shop links.
- [Build Guide (PDF)](docs/3D%20Printed%20WiFi%20Word%20Clock%2C%20ESP8266%20and%2081%20LEDs%20-%20remix%20-%20Build%20Guide.pdf)

## Repository contents

- `print-files/` - the 6 print files (STL): back, divider, English front, Dutch front, controller case bottom and top, unchanged from the original.
- `firmware/` - the firmware adapted by Hawkridge (NTP time with a time-zone string, password check for the setup network and OTA, brightness cap), with host unit tests in `firmware/host-tests/` and the PlatformIO project; `firmware/README.md` lists every change. `.github/workflows/firmware.yml` runs the host tests and a D1 mini compile on every change.
- `source/upstream/` - the files attached to the original Instructable (`E4XQBKMLDU9ARS2, modified 2024-05-24`): the STL files, the original sketch and its header files in `files/` (the default setup password replaced by a placeholder), and the author's photos in `images/`.
- `docs/` - this build guide as Markdown and PDF, the Bill of Material PDF, the upstream file manifest with hashes, the Instructable record and its licence record.
- `images/` - cover image.

## Credits and license

Original design, files and photos: Oehoe83 (J den Uijl), 3D Printed WiFi Word Clock - https://www.instructables.com/3D-Printed-WiFi-Word-Clock/ (Instructable `E4XQBKMLDU9ARS2, modified 2024-05-24`).

GNU General Public License v3.0 - see `LICENSE`. The original Instructable, its print files, code and photos were published by Oehoe83 under the GPL (Instructables licence record in `docs/upstream-license.txt`; the code headers say GPL v3 or later). The adapted firmware is GPL-3.0-or-later as well.

Changes in this repository: a new build guide (firmware first, printing with the nut pause, LED matrix, wiring table, assembly, Wi-Fi setup, power and troubleshooting) and Bill of Material, and the firmware adapted by Hawkridge in `firmware/`: time from NTP servers with a POSIX time-zone string instead of the web time service the original used (it no longer answers), no default password, a brightness cap of 64 and a dark start-up. Print files unchanged.
