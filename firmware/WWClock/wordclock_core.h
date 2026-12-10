/*
WWClock. 3D printed WiFi Wordclock - hardware-independent helpers

Copyright (C) 2024 J den Uijl
Changes Copyright (C) 2026 Hawkridge (firmware adapted by Hawkridge, not by the original designer)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License
as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
See the GNU General Public License for more details.

Change note (Hawkridge, 2026-12-10): new file. Pure functions used by WWClock.ino and by the host unit tests in
../host-tests: password check for the WiFiManager portal and OTA, brightness cap for the 81-LED matrix, local time
from SNTP epoch seconds via the POSIX TZ string, and the 6-hour "no time" rule of the original sketch.
No Arduino headers here so the file compiles with a normal C++ compiler.
*/
#ifndef WORDCLOCK_CORE_H
#define WORDCLOCK_CORE_H

#include <stdint.h>
#include <string.h>
#include <time.h>

namespace wwcore {

// ---------------------------------------------------------------------------------------------------------------
// Passwords (WiFiManager AP and ArduinoOTA). WiFiManager/WPA2 needs at least 8 characters.
// ---------------------------------------------------------------------------------------------------------------
static const size_t MIN_PASSWORD_LEN = 8;

// Returns true when the password may be used: not NULL, at least 8 characters and not one of the shipped or
// obvious placeholders. The comparison against placeholders ignores ASCII case.
inline bool passwordAcceptable(const char *pw) {
  if (pw == 0) return false;
  size_t n = strlen(pw);
  if (n < MIN_PASSWORD_LEN) return false;
  static const char *const placeholders[] = {
      "set-your-own-password", "set-your-own-ota-password", "change-me", "changeme", "change_me",
      "password", "password1", "12345678", "123456789", "01234567", "00000000", "11111111", "abcdefgh", "qwertyui",
      "your-password", "yourpassword", "wwclock1", "wwclock123"};
  for (size_t i = 0; i < sizeof(placeholders) / sizeof(placeholders[0]); i++) {
    const char *p = placeholders[i];
    if (strlen(p) != n) continue;
    bool same = true;
    for (size_t k = 0; k < n; k++) {
      char a = pw[k], b = p[k];
      if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
      if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
      if (a != b) { same = false; break; }
    }
    if (same) return false;
  }
  // Anything that still contains the template marker is a placeholder too.
  if (strstr(pw, "set-your-own") != 0) return false;
  return true;
}

// ---------------------------------------------------------------------------------------------------------------
// Brightness cap.
// Worst case per SK6812 RGBW LED with all four channels at 255: 4 x 20 mA = 80 mA. 81 LEDs = 6.48 A at full scale.
// Adafruit_NeoPixel::setBrightness(b) scales every channel by (b + 1) / 256.
// Fixed load: about 1 mA idle per LED (81 mA) + D1 mini with Wi-Fi about 80 mA = 0.161 A.
// Budget: stay under 2.0 A for all 81 LEDs on full white -> (b + 1) / 256 * 6.48 + 0.161 < 2.0 -> b <= 71.
// MAX_SAFE_BRIGHTNESS = 64 leaves margin: 65/256 * 6.48 + 0.161 = 1.81 A.
// ---------------------------------------------------------------------------------------------------------------
static const int LED_COUNT = 81;
static const int MA_PER_CHANNEL_FULL = 20;
static const int CHANNELS = 4;
static const int FIXED_LOAD_MA = 161;
static const int CURRENT_LIMIT_MA = 2000;
static const int MAX_SAFE_BRIGHTNESS = 64;

inline int capBrightness(int requested) {
  if (requested < 0) return 0;
  if (requested > MAX_SAFE_BRIGHTNESS) return MAX_SAFE_BRIGHTNESS;
  return requested;
}

// Estimated supply current in mA with every LED at full white (all channels 255) after setBrightness(b).
inline long fullWhiteCurrentMilliamps(int brightness) {
  long full = (long)LED_COUNT * CHANNELS * MA_PER_CHANNEL_FULL;  // 6480 mA
  return FIXED_LOAD_MA + (full * (brightness + 1)) / 256;
}

// ---------------------------------------------------------------------------------------------------------------
// Time. The ESP8266 core applies the TZ string given to configTime(); localtime_r() then returns local time with
// daylight saving. These helpers do the same on a host after setenv("TZ", ...) + tzset().
// ---------------------------------------------------------------------------------------------------------------
// SNTP not yet answered: the ESP8266 clock starts at 1970. Anything before 2024-01-01 counts as "no time".
static const time_t MIN_VALID_EPOCH = 1704067200;  // 2024-01-01T00:00:00Z

inline bool epochValid(time_t t) { return t >= MIN_VALID_EPOCH; }

// Local hour (0-23), minute (0-59) and optionally second for epoch seconds, using the TZ rule that is active in
// this process. Returns false (outputs untouched) before the first valid time.
inline bool localHourMinute(time_t t, int *hour, int *minute, int *second = 0) {
  if (!epochValid(t)) return false;
  struct tm lt;
  if (localtime_r(&t, &lt) == 0) return false;
  *hour = lt.tm_hour;
  *minute = lt.tm_min;
  if (second != 0) *second = lt.tm_sec;
  return true;
}

// Same rule as the original sketch (WWClock.ino:208): no successful time update for 6 hours -> "notime" indicator.
static const unsigned long NO_TIME_AFTER_MS = 21600000UL;

// millis() is 32 bits on the ESP8266; uint32_t keeps the wrap-around behaviour identical on a 64-bit test host.
inline bool timeIsStale(bool everSynced, uint32_t lastSyncMs, uint32_t nowMs) {
  if (!everSynced) return true;
  return (uint32_t)(nowMs - lastSyncMs) > (uint32_t)NO_TIME_AFTER_MS;  // unsigned subtraction survives the wrap
}

}  // namespace wwcore

#endif
