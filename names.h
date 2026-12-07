#pragma once
#include <assert.h>
#include <stddef.h>
#include <string.h>
#include "dex.h"
#include "items.h"
#include "i18n.h"
#include "trainer_names_he.h"

// Display names in the active language. DEX_TBL and ITEM_TBL hold the English
// names; Hebrew has its own spellings (DEX_NAME_HE, ITEM_NAME_HE). The tables
// are static const in their headers, so every translation unit has its own
// copy: these stay static inline to find the index in that same copy.

static inline const char *dexName(const DexEntry &d) {
  const ptrdiff_t i = &d - DEX_TBL;
  assert(i >= 0 && i <= DEX_COUNT);
  return gLang == LANG_HE ? DEX_NAME_HE[i] : d.name;
}

static const char *const ITEM_NAME_HE[] = {
  "-", "פוקדור", "כדור גדול", "כדור על", "כדור מאסטר",
  "שיקוי", "שיקוי סופר", "שיקוי היפר", "ריפוי מלא",
  "חלבון", "ברזל", "פחמימות",
};
static_assert(sizeof(ITEM_NAME_HE) / sizeof(ITEM_NAME_HE[0]) == ITEM_COUNT, "one Hebrew name per ItemKey");

// A fixed English label of trainers.h or avatars.h (leader, gym town, avatar)
// in the active language; tools/gen_trainer_names_he.py checks that every one
// has a Hebrew spelling.
static inline const char *trainerLabel(const char *en) {
  if (gLang != LANG_HE || !en) return en;
  int lo = 0, hi = TRAINER_LABEL_HE_COUNT - 1;
  while (lo <= hi) {
    const int mid = (lo + hi) / 2;
    const int c = strcmp(en, TRAINER_LABEL_HE[mid].en);
    if (c == 0) return TRAINER_LABEL_HE[mid].he;
    if (c < 0) hi = mid - 1; else lo = mid + 1;
  }
  return en;
}

// "Lv." before a level number in the compact labels (battle boxes, party
// bubbles, gym rows); Hebrew spells the word out.
static inline const char *levelPrefix() { return gLang == LANG_HE ? "רמה " : "Lv."; }

// The battery tag next to the percentage in the settings header.
static inline const char *batteryLabel(bool charging) {
  if (gLang == LANG_HE) return charging ? "טעינה" : "סוללה";
  return charging ? "CHG" : "BAT";
}

static inline const char *itemName(const ItemEntry &e) {
  const ptrdiff_t i = &e - ITEM_TBL;
  assert(i >= 0 && i < ITEM_COUNT);
  return gLang == LANG_HE ? ITEM_NAME_HE[i] : e.name;
}

// Copies src into dst (size bytes, always terminated) without cutting a UTF-8
// character in half, so a Hebrew name that does not fit loses whole letters.
static inline void copyName(char *dst, size_t size, const char *src) {
  assert(dst && size > 0);
  size_t n = 0;
  while (src && src[n] && n + 1 < size) n++;
  while (n > 0 && src[n] && ((uint8_t)src[n] & 0xC0) == 0x80) n--;
  memcpy(dst, src, n);
  dst[n] = 0;
}

// Characters (not bytes) in UTF-8 text: what a layout that picks a text size
// by length means by "length".
static inline size_t textChars(const char *s) {
  size_t n = 0;
  for (const unsigned char *p = (const unsigned char *)s; p && *p; p++) n += (*p & 0xC0) != 0x80;
  return n;
}
