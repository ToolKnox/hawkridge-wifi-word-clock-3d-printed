// Host unit tests for wordclock_core.h: password gate, brightness cap, TZ/DST via POSIX TZ strings, 6-hour rule.
// Build: g++ -std=c++11 -I../WWClock test_core.cpp -o test_core
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "wordclock_core.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { failures++; printf("FAIL %s:%d ", __FILE__, __LINE__); \
  printf(__VA_ARGS__); printf("\n"); } } while (0)

static void useTZ(const char *tz) {
  setenv("TZ", tz, 1);
  tzset();
}

// h:m local for a UTC epoch under the TZ string currently set.
static void expectLocal(const char *tz, time_t utc, int eh, int em, const char *what) {
  useTZ(tz);
  int h = -1, m = -1, s = -1;
  bool ok = wwcore::localHourMinute(utc, &h, &m, &s);
  CHECK(ok && h == eh && m == em, "%s [%s] epoch %ld -> %02d:%02d, expected %02d:%02d", what, tz, (long)utc, h, m, eh, em);
}

int main() {
  // --- Password gate (portal + OTA). Negative cases first.
  const char *refused[] = {"set-your-own-password", "SET-YOUR-OWN-PASSWORD", "set-your-own-password-2", "password",
                           "12345678", "01234567", "changeme", "short", "1234567", ""};
  for (size_t i = 0; i < sizeof(refused) / sizeof(refused[0]); i++)
    CHECK(!wwcore::passwordAcceptable(refused[i]), "placeholder/short password accepted: '%s' -> portal must be refused",
          refused[i]);
  CHECK(!wwcore::passwordAcceptable(0), "NULL password accepted");
  CHECK(wwcore::passwordAcceptable("Kl0ck-Garage-77"), "good password refused");
  CHECK(wwcore::passwordAcceptable("abcd1234"), "8-char password refused");

  // --- Brightness cap
  CHECK(wwcore::capBrightness(255) == 64, "request 255 -> %d, expected 64", wwcore::capBrightness(255));
  CHECK(wwcore::capBrightness(64) == 64, "64 -> %d", wwcore::capBrightness(64));
  CHECK(wwcore::capBrightness(20) == 20, "20 -> %d", wwcore::capBrightness(20));
  CHECK(wwcore::capBrightness(-5) == 0, "-5 -> %d", wwcore::capBrightness(-5));
  long capped = wwcore::fullWhiteCurrentMilliamps(wwcore::capBrightness(255));
  CHECK(capped < wwcore::CURRENT_LIMIT_MA, "81 LEDs full white at cap = %ld mA, limit %d", capped, wwcore::CURRENT_LIMIT_MA);
  CHECK(wwcore::fullWhiteCurrentMilliamps(255) > 6000, "uncapped estimate %ld mA", wwcore::fullWhiteCurrentMilliamps(255));
  // The cap is not over-conservative by mistake: 72 would already exceed 2 A.
  CHECK(wwcore::fullWhiteCurrentMilliamps(72) >= wwcore::CURRENT_LIMIT_MA, "72 -> %ld mA", wwcore::fullWhiteCurrentMilliamps(72));
  printf("full white at cap %d: %ld mA (limit %d mA); at 255: %ld mA\n", wwcore::MAX_SAFE_BRIGHTNESS, capped, wwcore::CURRENT_LIMIT_MA,
         wwcore::fullWhiteCurrentMilliamps(255));

  // --- No time before SNTP (ESP8266 clock starts in 1970)
  int h = 99, m = 99;
  CHECK(!wwcore::localHourMinute(0, &h, &m), "epoch 0 treated as valid");
  CHECK(!wwcore::localHourMinute(86400 * 365, &h, &m), "1971 treated as valid");
  CHECK(h == 99 && m == 99, "outputs touched on invalid time");

  // --- TZ / DST transitions via POSIX TZ strings
  const char *CET = "CET-1CEST,M3.5.0,M10.5.0/3";
  // 2026-03-29 spring forward at 01:00 UTC (02:00 CET -> 03:00 CEST)
  expectLocal(CET, 1774745999, 1, 59, "CET before spring forward");   // 2026-03-29T00:59:59Z
  expectLocal(CET, 1774746000, 3, 0, "CET after spring forward");     // 2026-03-29T01:00:00Z
  // 2026-10-25 fall back at 01:00 UTC (03:00 CEST -> 02:00 CET)
  expectLocal(CET, 1792889999, 2, 59, "CEST before fall back");       // 2026-10-25T00:59:59Z
  expectLocal(CET, 1792890000, 2, 0, "CET after fall back");          // 2026-10-25T01:00:00Z
  expectLocal(CET, 1767225600, 1, 0, "CET winter new year");          // 2026-01-01T00:00:00Z
  const char *EST = "EST5EDT,M3.2.0,M11.1.0";
  // 2026-03-08 02:00 EST -> 03:00 EDT at 07:00 UTC; 2026-11-01 02:00 EDT -> 01:00 EST at 06:00 UTC
  expectLocal(EST, 1772953199, 1, 59, "EST before spring forward");   // 2026-03-08T06:59:59Z
  expectLocal(EST, 1772953200, 3, 0, "EDT after spring forward");     // 2026-03-08T07:00:00Z
  expectLocal(EST, 1793512799, 1, 59, "EDT before fall back");        // 2026-11-01T05:59:59Z
  expectLocal(EST, 1793512800, 1, 0, "EST after fall back");          // 2026-11-01T06:00:00Z
  expectLocal("MST7", 1783339200, 5, 0, "Arizona no DST in July");    // 2026-07-06T12:00:00Z
  expectLocal("GMT0BST,M3.5.0/1,M10.5.0", 1783339200, 13, 0, "UK summer");

  // --- 6-hour stale rule (WWClock.ino:208), including millis() wrap-around
  CHECK(wwcore::timeIsStale(false, 0, 1000), "never synced must be stale");
  CHECK(!wwcore::timeIsStale(true, 1000, 1000 + 21600000UL), "exactly 6 h is not yet stale");
  CHECK(wwcore::timeIsStale(true, 1000, 1000 + 21600001UL), "6 h + 1 ms must be stale");
  CHECK(!wwcore::timeIsStale(true, 0xFFFFF000UL, 0x00001000UL), "millis wrap treated as stale");

  printf("core: %d checks, %d failures\n", checks, failures);
  return failures ? 1 : 0;
}
