// Checks the positional STRINGS table: a language row with too few entries is
// zero-padded by the compiler with no diagnostic, which silently shifts every
// string after the gap. Also enforces the ASCII-only rule (the bitmap font has
// no glyphs for accents). Hebrew is the exception: its letters come from
// uifont_he.h, so the HE row may use exactly the characters that font has.
#include "Arduino.h"
#include "Preferences.h"
// linked against the same core as every other suite, so it needs the same
// hardware stubs even though it only exercises the string table
#ifndef TAMA_NATIVE_TEST
uint32_t g_seed = 1;
FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
bool wasPressed = false;
uint32_t millis() { return 0; }
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
void sfxPlay(uint8_t) {}
#endif
#include "i18n.h"
#include "moves.h"
#include <cstdio>
#include <cstring>
#include "../../../bidi.h"
#include "../../../uifont_he.h"

// Every character is printable ASCII or one uifont_he.h draws.
static bool drawable(const char *v) {
  const char *end = v + strlen(v);
  while (v < end) {
    uint32_t cp = bidi::decodeUtf8(v, end);
    if (cp >= 32 && cp < 127) continue;
    bool found = false;
    for (uint16_t c : UIF_EXT_CP) found = found || c == cp;
    if (!found) return false;
  }
  return true;
}

static size_t chars(const char *v) {
  size_t n = 0;
  for (const unsigned char *p = (const unsigned char *)v; *p; p++) n += (*p & 0xC0) != 0x80;
  return n;
}

// STRINGS is file-static, so go through the same accessor the firmware uses.
static const char *LANG[] = { "ES", "EN", "FR", "DE", "IT", "PT", "NL", "HE" };

int main() {
  int bad = 0;
  for (int l = 0; l < LANG_COUNT; l++)
    for (int s = 0; s < STR_COUNT; s++) {
      setLang((Lang)l);
      const char *v = T((StrId)s);
      if (!v) { printf("NULL  %s index %d\n", LANG[l], s); bad++; continue; }
      if (l == LANG_HE) {
        if (!drawable(v)) { printf("NO GLYPH  %s index %d: \"%s\"\n", LANG[l], s, v); bad++; }
        continue;
      }
      for (const unsigned char *p = (const unsigned char *)v; *p; p++)
        if (*p > 0x7F) { printf("NON-ASCII  %s index %d: \"%s\"\n", LANG[l], s, v); bad++; break; }
    }
  for (int l = 0; l < LANG_COUNT; l++) {
    int translated = 0;
    setLang((Lang)l);
    for (int move = 0; move < MOVE_COUNT; move++) {
      const char *value = moveName((uint8_t)move);
      if (!value) { printf("NULL MOVE  %s index %d\n", LANG[l], move); bad++; continue; }
      if (l == LANG_HE) {
        if (!drawable(value)) { printf("NO GLYPH MOVE  %s index %d: \"%s\"\n", LANG[l], move, value); bad++; }
      } else for (const unsigned char *p = (const unsigned char *)value; *p; p++)
        if (*p > 0x7F) { printf("NON-ASCII MOVE  %s index %d: \"%s\"\n", LANG[l], move, value); bad++; break; }
      if (move && strcmp(value, MOVE_TBL[move].name)) translated++;
      if (chars(value) > 23) { printf("LONG MOVE  %s index %d: \"%s\"\n", LANG[l], move, value); bad++; }
    }
    if (l == LANG_EN && translated) { printf("EN move names drifted from MOVE_TBL\n"); bad++; }
    if (l != LANG_EN && !translated) { printf("%s move table silently fell back to English\n", LANG[l]); bad++; }
  }
  static const char *EMBER[LANG_COUNT] = {
    "ASCUAS", "EMBER", "FLAMMECHE", "GLUT", "BRACIERE", "BRASA", "GLOEDVONK", "גחלים"
  };
  for (int l = 0; l < LANG_COUNT; l++) {
    setLang((Lang)l);
    if (strcmp(moveName(MV_EMBER), EMBER[l])) {
      printf("MOVE ORDER  %s expected %s, got %s\n", LANG[l], EMBER[l], moveName(MV_EMBER));
      bad++;
    }
  }
  printf("%s: %d languages x %d strings + %d x %d move names\n",
         bad ? "FAIL" : "PASS", LANG_COUNT, STR_COUNT, LANG_COUNT, MOVE_COUNT);
  return bad ? 1 : 0;
}
