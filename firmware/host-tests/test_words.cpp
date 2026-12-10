// Host unit tests for the WWClock word logic (EN.h / NL.h) with a 9x9 clock config.
// Build one binary per language:  g++ -std=c++11 -DLANG_EN -I../WWClock test_words.cpp -o test_words_en
//                                 g++ -std=c++11 -DLANG_NL -I../WWClock test_words.cpp -o test_words_nl
// The firmware headers are included unchanged; only the globals WWClock.ino defines before them are provided here.
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include <set>

const int cs = 0;
const int ds = 1;
int hour, minute;
#define NEO_GRB 0
#define NEO_GRBW 0

#if defined(LANG_EN)
#include "EN9x9.h"
#include "EN.h"
static const char *LANG = "EN";
// Letter grid from the comment in EN9x9.h (row 0 = top)
static const char *GRID[9] = {"AUQUARTER", "TWENTYTEN", "FIVEXHALF", "PASTOFTWO", "FOURTHREE",
                              "SEVENFIVE", "ELEVENINE", "ONEIGHTEN", "TWELVESIX"};
static const char *HOURWORD[12] = {"ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX",
                                   "SEVEN", "EIGHT", "NINE", "TEN", "ELEVEN", "TWELVE"};
#elif defined(LANG_NL)
#include "NL9x9.h"
#include "NL.h"
static const char *LANG = "NL";
static const char *GRID[9] = {"KWARTTIEN", "VIJFWVOOR", "OVERIHALF", "ACHTFTWEE", "VIERIVIJF",
                              "DRIELFZES", "TWAALFEEN", "ZEVENEGEN", "TIENMPUUR"};
static const char *HOURWORD[12] = {"EEN", "TWEE", "DRIE", "VIER", "VIJF", "ZES",
                                   "ZEVEN", "ACHT", "NEGEN", "TIEN", "ELF", "TWAALF"};
#else
#error define LANG_EN or LANG_NL
#endif

#include "wordclock_core.h"

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { failures++; printf("FAIL %s:%d ", __FILE__, __LINE__); \
  printf(__VA_ARGS__); printf("\n"); } } while (0)

typedef std::set<std::pair<int, int> > Cells;

static Cells maskCells(const int m[rows]) {
  Cells c;
  for (int a = 0; a < rows; a++)
    for (int b = 0; b < cols; b++)
      if ((m[a] >> (cols - 1 - b)) & 1) c.insert(std::make_pair(a, b));
  return c;
}

static std::string spell(const int m[rows]) {
  std::string s;
  for (int a = 0; a < rows; a++)
    for (int b = 0; b < cols; b++)
      if ((m[a] >> (cols - 1 - b)) & 1) s += GRID[a][b];
  return s;
}

static Cells litCells() {
  Cells c;
  for (int a = 0; a < rows; a++)
    for (int b = 0; b < cols; b++)
      if (state[cs][a][b][0] || state[cs][a][b][1] || state[cs][a][b][2] || state[cs][a][b][3])
        c.insert(std::make_pair(a, b));
  return c;
}

static void clearState() { memset(state, 0, sizeof(state)); }

static void addAll(Cells &dst, const int m[rows]) {
  Cells c = maskCells(m);
  dst.insert(c.begin(), c.end());
}

// Independent expectation of the upstream behaviour: the clock shows the NEXT five-minute step
// (minute 0-4 -> "five past", 55-59 -> next hour "o'clock").
static Cells expected(int h24, int m, int *shownHour) {
  Cells e;
  int slot = m / 5;  // 0..11
#if defined(LANG_EN)
  int h = h24 + (m >= 30 ? 1 : 0);
  switch (slot) {
    case 0: addAll(e, five); addAll(e, past); break;
    case 1: addAll(e, ten); addAll(e, past); break;
    case 2: addAll(e, quarter); addAll(e, past); break;
    case 3: addAll(e, twenty); addAll(e, past); break;
    case 4: addAll(e, twenty); addAll(e, five); addAll(e, past); break;
    case 5: addAll(e, half); addAll(e, past); break;
    case 6: addAll(e, twenty); addAll(e, five); addAll(e, to); break;
    case 7: addAll(e, twenty); addAll(e, to); break;
    case 8: addAll(e, quarter); addAll(e, to); break;
    case 9: addAll(e, ten); addAll(e, to); break;
    case 10: addAll(e, five); addAll(e, to); break;
    case 11: addAll(e, oclock); break;
  }
#else
  int h = h24 + (m >= 15 ? 1 : 0);  // Dutch: "tien voor half vier" = 3:20
  switch (slot) {
    case 0: addAll(e, five); addAll(e, past); break;                    // vijf over
    case 1: addAll(e, ten); addAll(e, past); break;                     // tien over
    case 2: addAll(e, quarter); addAll(e, past); break;                 // kwart over
    case 3: addAll(e, ten); addAll(e, to); addAll(e, half); break;      // tien voor half
    case 4: addAll(e, five); addAll(e, to); addAll(e, half); break;     // vijf voor half
    case 5: addAll(e, half); break;                                     // half
    case 6: addAll(e, five); addAll(e, past); addAll(e, half); break;   // vijf over half
    case 7: addAll(e, ten); addAll(e, past); addAll(e, half); break;    // tien over half
    case 8: addAll(e, quarter); addAll(e, to); break;                   // kwart voor
    case 9: addAll(e, ten); addAll(e, to); break;                       // tien voor
    case 10: addAll(e, five); addAll(e, to); break;                     // vijf voor
    case 11: addAll(e, oclock); break;                                  // uur
  }
#endif
  h %= 24;
  int h12 = h % 12;
  if (h12 == 0) h12 = 12;
  addAll(e, hours[h12 - 1]);
  *shownHour = h12;
  return e;
}

int main() {
  // 1. Every word mask spells the intended letters on the printed front.
  for (int i = 0; i < 12; i++) CHECK(spell(hours[i]) == HOURWORD[i], "%s hour %d spells %s", LANG, i + 1, spell(hours[i]).c_str());
#if defined(LANG_EN)
  CHECK(spell(five) == "FIVE", "five=%s", spell(five).c_str());
  CHECK(spell(ten) == "TEN", "ten=%s", spell(ten).c_str());
  CHECK(spell(quarter) == "QUARTER", "quarter=%s", spell(quarter).c_str());
  CHECK(spell(twenty) == "TWENTY", "twenty=%s", spell(twenty).c_str());
  CHECK(spell(half) == "HALF", "half=%s", spell(half).c_str());
  CHECK(spell(past) == "PAST", "past=%s", spell(past).c_str());
  CHECK(spell(to) == "TO", "to=%s", spell(to).c_str());
  CHECK(spell(oclock) == "", "oclock (no letters on 9x9 EN)=%s", spell(oclock).c_str());
#else
  CHECK(spell(five) == "VIJF", "five=%s", spell(five).c_str());
  CHECK(spell(ten) == "TIEN", "ten=%s", spell(ten).c_str());
  CHECK(spell(quarter) == "KWART", "quarter=%s", spell(quarter).c_str());
  CHECK(spell(half) == "HALF", "half=%s", spell(half).c_str());
  CHECK(spell(past) == "OVER", "past=%s", spell(past).c_str());
  CHECK(spell(to) == "VOOR", "to=%s", spell(to).c_str());
  CHECK(spell(oclock) == "UUR", "oclock=%s", spell(oclock).c_str());
#endif

  // 2. setClock() for every minute 0-59 of every hour 0-23 (covers the hour roll-over and midnight/noon).
  int minuteCases = 0;
  for (int h24 = 0; h24 < 24; h24++) {
    for (int m = 0; m < 60; m++) {
      clearState();
      hour = h24;
      minute = m;
      setClock();
      int shown = 0;
      Cells exp = expected(h24, m, &shown);
      Cells got = litCells();
      CHECK(got == exp, "%s %02d:%02d lit %zu cells, expected %zu (hour word %s)", LANG, h24, m, got.size(), exp.size(),
            HOURWORD[shown - 1]);
      CHECK(hour >= 1 && hour <= 12, "%s %02d:%02d hour after setClock = %d", LANG, h24, m, hour);
      minuteCases++;
    }
  }
  CHECK(minuteCases == 24 * 60, "cases %d", minuteCases);

  // 3. Explicit roll-over spot checks (readable failures if the table above is wrong).
  struct { int h, m; const char *hw; } ro[] = {
#if defined(LANG_EN)
      {9, 29, "NINE"}, {9, 30, "TEN"}, {11, 59, "TWELVE"}, {12, 30, "ONE"}, {23, 30, "TWELVE"}, {0, 10, "TWELVE"},
#else
      {9, 14, "NEGEN"}, {9, 15, "TIEN"}, {11, 59, "TWAALF"}, {12, 15, "EEN"}, {23, 15, "TWAALF"}, {0, 10, "TWAALF"},
#endif
  };
  for (size_t i = 0; i < sizeof(ro) / sizeof(ro[0]); i++) {
    clearState();
    hour = ro[i].h;
    minute = ro[i].m;
    setClock();
    CHECK(strcmp(HOURWORD[hour - 1], ro[i].hw) == 0, "%s %02d:%02d shows %s, expected %s", LANG, ro[i].h, ro[i].m,
          HOURWORD[hour - 1], ro[i].hw);
  }

  // 4. Shipped config: default brightness within the cap, animations off, placeholder passwords refused.
  CHECK(brightness <= wwcore::MAX_SAFE_BRIGHTNESS, "config brightness %d > cap", brightness);
  CHECK(wwcore::capBrightness(brightness) == brightness, "config brightness not a capped value");
  CHECK(animationType == 0, "animationType %d", animationType);
  CHECK(!wwcore::passwordAcceptable(WMPSK), "shipped WMPSK accepted -> portal would start with a placeholder");
  CHECK(!wwcore::passwordAcceptable(OTAPSK), "shipped OTAPSK accepted -> OTA would start with a placeholder");
  CHECK(std::string(TZ_STRING).size() > 0, "TZ_STRING empty");

  // 5. Boot frame: the WIFI indicator is a few letters, never the full matrix.
  CHECK(maskCells(wifi).size() > 0 && maskCells(wifi).size() < 81, "wifi indicator %zu cells", maskCells(wifi).size());

  printf("%s words: %d checks, %d failures\n", LANG, checks, failures);
  return failures ? 1 : 0;
}
