// Hebrew: bidi.h puts right-to-left text in drawing order, uifont_he.h has a
// glyph for every character the Hebrew tables use, and names.h never cuts a
// UTF-8 letter in half. Pure: no sketch, no SD, no clock.
#include "Arduino.h"
#include "Preferences.h"
// linked against the same core as every other suite, so it needs the same
// hardware stubs even though it only exercises text and tables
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
#include "../../../bidi.h"
#include "../../../uifont_he.h"
#include "../../../names.h"
#include "../../../battle.h"
#include "../../../types.h"
#include "../../../trainers.h"
#include "../../../avatars.h"
#include <cstdio>
#include <cstring>
#include <string>

// gLang lives in i18n.cpp; the checks set it with setLang().

static int bad = 0;
static void ck(bool ok, const char *what) {
  printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) bad++;
}

static std::string visual(const char *s) {
  char out[512];
  bidi::bidiRtlVisual(s, out, sizeof out);
  return out;
}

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

static bool hasHebrew(const char *v) {
  const char *end = v + strlen(v);
  while (v < end)
    if (bidi::isHebrew(bidi::decodeUtf8(v, end))) return true;
  return false;
}

int main() {
  setLang(LANG_HE);
  // bidi.h
  ck(visual("PIKACHU") == "PIKACHU", "ASCII text is left alone");
  ck(visual("שלום") == "םולש", "Hebrew letters run right to left");
  ck(visual("שיא חדש!") == "!שדח איש", "trailing punctuation goes to the left end");
  ck(visual("פוקדקס 3/151") == "3/151 סקדקופ", "numbers keep their own order");
  ck(visual("כוח +5") == "+5 חוכ", "a sign stays glued to its number");
  ck(visual("חיים אחד: 19 h 40 min") == "19 h 40 min :דחא םייח", "a Latin run between numbers stays one block");
  ck(visual("< צוות") == "תווצ >", "brackets and arrows are mirrored");
  ck(visual("") == "", "empty text");

  // uifont_he.h: every Hebrew table can be drawn
  int undrawable = 0, notHebrew = 0;
  for (int d = 1; d <= DEX_COUNT; d++) {
    if (!drawable(DEX_NAME_HE[d])) { printf("  no glyph: dex %d %s\n", d, DEX_NAME_HE[d]); undrawable++; }
    if (!hasHebrew(DEX_NAME_HE[d])) { printf("  not Hebrew: dex %d %s\n", d, DEX_NAME_HE[d]); notHebrew++; }
  }
  ck(undrawable == 0, "every Hebrew species name has glyphs");
  ck(notHebrew == 0, "every species has a Hebrew spelling");
  undrawable = 0;
  for (int k = 0; k < ITEM_COUNT; k++) undrawable += !drawable(ITEM_NAME_HE[k]);
  ck(undrawable == 0, "every Hebrew item name has glyphs");
  for (int r = 0; r < REGION_COUNT; r++) {
    const char *he = regionLabel(REGIONS[r].name);
    if (!hasHebrew(he) || !drawable(he)) { printf("  region %s -> %s\n", REGIONS[r].name, he); undrawable++; }
  }
  ck(undrawable == 0, "every region has a drawable Hebrew name");
  ck(UIF_MICRO_EXT.count == sizeof(UIF_EXT_CP) / sizeof(UIF_EXT_CP[0]), "the micro size has every extra glyph");

  undrawable = 0;
  for (int t = 0; t < TYPE_COUNT; t++)
    if (!hasHebrew(typeName(t)) || !drawable(typeName(t))) { printf("  type %d: %s\n", t, typeName(t)); undrawable++; }
  ck(undrawable == 0, "every type has a drawable Hebrew name");
  undrawable = 0;
  int labels = 0;
  auto checkLabel = [&](const char *en) {
    const char *he = trainerLabel(en);
    labels++;
    if (he == en || !hasHebrew(he) || !drawable(he)) { printf("  label %s -> %s\n", en, he); undrawable++; }
  };
  for (int r = 0; r < GYM_REGIONS; r++)
    for (int i = 0; i < TRAINER_COUNT; i++) {
      checkLabel(TRAINER_SETS[r].list[i].name);
      checkLabel(TRAINER_SETS[r].list[i].place);
    }
  for (int a = 0; a < AVATAR_COUNT; a++) checkLabel(AVATARS[a].name);
  ck(labels > 0 && undrawable == 0, "every trainer, gym town and avatar has a drawable Hebrew name");
  for (int i = 1; i < TRAINER_LABEL_HE_COUNT; i++)
    if (strcmp(TRAINER_LABEL_HE[i - 1].en, TRAINER_LABEL_HE[i].en) >= 0) undrawable++;
  ck(undrawable == 0, "the trainer label table is sorted for the binary search");
  ck(!strcmp(levelPrefix(), "רמה ") && !strcmp(batteryLabel(false), "סוללה"), "level and battery tags are Hebrew");

  // names.h
  ck(!strcmp(dexName(DEX_TBL[25]), "פיקאצ'ו"), "dexName() is Hebrew in LANG_HE");
  ck(!strcmp(itemName(ITEM_TBL[1]), "פוקדור"), "itemName() is Hebrew in LANG_HE");
  setLang(LANG_EN);
  ck(!strcmp(dexName(DEX_TBL[25]), DEX_TBL[25].name), "dexName() is English in LANG_EN");
  ck(!strcmp(regionLabel("KANTO"), "KANTO"), "regionLabel() is unchanged in LANG_EN");
  ck(!strcmp(trainerLabel("BROCK"), "BROCK") && !strcmp(typeName(T_FIRE), "FIRE") && !strcmp(levelPrefix(), "Lv."), "trainer, type and level labels are unchanged in LANG_EN");
  setLang(LANG_HE);
  char buf[6];
  copyName(buf, sizeof buf, "פיקאצ'ו");     // 2-byte letters: 4 bytes + NUL fit, a 3rd letter would not
  ck(!strcmp(buf, "פי"), "copyName() drops a letter that does not fit, never half of one");
  copyName(buf, sizeof buf, "ABCDEFGH");
  ck(!strcmp(buf, "ABCDE"), "copyName() cuts ASCII at the size");
  ck(textChars("פיקאצ'ו") == 7 && textChars("PIKA") == 4 && textChars("") == 0, "textChars() counts letters, not bytes");

  int longest = 0;
  for (int d = 1; d <= DEX_COUNT; d++) {
    int n = (int)strlen(DEX_NAME_HE[d]);
    if (n > longest) longest = n;
  }
  ck(longest < (int)sizeof(Combatant{}.name), "every Hebrew species name fits Combatant::name");

  printf("%s: hebrew\n", bad ? "FAIL" : "PASS");
  return bad ? 1 : 0;
}
