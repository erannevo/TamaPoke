#pragma once
#include <stddef.h>
#include <stdint.h>

// Right-to-left text for Hebrew. Arduino_GFX draws glyphs left to right in the
// order they come, so a Hebrew string has to be put into visual order before
// it is printed. This is a small subset of the Unicode bidi algorithm, enough
// for the UI strings: a right-to-left paragraph with Hebrew words, Latin words
// (Pokemon names, "SD", "Lv10") and numbers ("3/151", "+5", "12:30").
//
//  - Hebrew letters run right to left.
//  - Latin words and numbers keep their own left-to-right order, as one block.
//    A sign or separator glued to a number belongs to it ("+5", "3/151").
//  - Spaces and punctuation between two left-to-right blocks join them
//    ("MR. MIME"); anywhere else they follow the paragraph, right to left.
//  - Brackets are mirrored when they end up in right-to-left text.
//
// Pure: no allocation, no globals; bidiRtlVisual() is safe to call every frame.

namespace bidi {

enum Kind : uint8_t { RTL, LTR, NEUTRAL, DIGIT, NUM_SEP };

constexpr bool isHebrew(uint32_t cp) {
  return (cp >= 0x0590 && cp <= 0x05FF) || (cp >= 0xFB1D && cp <= 0xFB4F);
}

constexpr Kind kindOf(uint32_t cp) {
  if (isHebrew(cp)) return RTL;
  if (cp >= '0' && cp <= '9') return DIGIT;
  if (cp == '+' || cp == '-' || cp == '/' || cp == ':' || cp == '.' || cp == ',' || cp == '%') return NUM_SEP;
  if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z') || (cp >= 0xC0 && cp <= 0x24F)) return LTR;
  // anything else (symbols such as ♀ ♂, malformed bytes) has no direction
  return NEUTRAL;
}

constexpr uint32_t mirrored(uint32_t cp) {
  switch (cp) {
    case '(': return ')';
    case ')': return '(';
    case '[': return ']';
    case ']': return '[';
    case '{': return '}';
    case '}': return '{';
    case '<': return '>';
    case '>': return '<';
    default: return cp;
  }
}

// Decodes one UTF-8 sequence at s (never past end). Malformed bytes come back
// as themselves, one at a time, so nothing is lost.
inline uint32_t decodeUtf8(const char *&s, const char *end) {
  uint8_t c = (uint8_t)*s++;
  int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
  if (extra == 0 || end - s < extra) return c;
  uint32_t cp = c & (0x3F >> extra);
  for (int i = 0; i < extra; i++) {
    uint8_t n = (uint8_t)s[i];
    if ((n & 0xC0) != 0x80) return c;
    cp = (cp << 6) | (n & 0x3F);
  }
  s += extra;
  return cp;
}

constexpr size_t kMaxChars = 160;  // longest UI string is well under this

// Writes the visual (left-to-right drawing) order of the logical UTF-8 string
// `in` to `out` and returns its length in bytes. `out` is always terminated;
// text that does not fit in kMaxChars characters or outSize bytes is cut.
inline size_t bidiRtlVisual(const char *in, char *out, size_t outSize) {
  if (!out || outSize == 0) return 0;
  out[0] = 0;
  if (!in) return 0;

  // each character keeps its original bytes (offset + length), so malformed
  // UTF-8 comes out exactly as it went in
  uint32_t cp[kMaxChars];
  uint16_t at[kMaxChars];
  uint8_t bytes[kMaxChars];
  bool ltr[kMaxChars];
  size_t n = 0;
  const char *end = in;
  while (*end) end++;
  for (const char *s = in; s < end && n < kMaxChars && s - in <= 0xFFFF; n++) {
    at[n] = (uint16_t)(s - in);
    cp[n] = decodeUtf8(s, end);
    bytes[n] = (uint8_t)(s - in - at[n]);
  }

  // 1. strong direction of letters; digits are left to right
  Kind k[kMaxChars];
  for (size_t i = 0; i < n; i++) k[i] = kindOf(cp[i]);
  for (size_t i = 0; i < n; i++) ltr[i] = (k[i] == LTR || k[i] == DIGIT);

  // 2. a sign or separator touching a digit belongs to the number:
  //    "+5", "3/151", "12:30", "50%". It stays neutral elsewhere ("...", "!?").
  for (size_t i = 0; i < n; i++) {
    if (k[i] != NUM_SEP) continue;
    bool digitAfter = i + 1 < n && k[i + 1] == DIGIT;
    bool digitBefore = i > 0 && k[i - 1] == DIGIT;
    bool leadingSign = (cp[i] == '+' || cp[i] == '-') && digitAfter && (i == 0 || k[i - 1] != DIGIT);
    bool between = digitBefore && digitAfter;
    bool percent = cp[i] == '%' && digitBefore;
    if (leadingSign || between || percent) ltr[i] = true;
  }

  // 3. neutrals (and unattached separators) between two left-to-right blocks
  //    join them; all other neutrals take the paragraph direction (RTL)
  for (size_t i = 0; i < n; i++) {
    if (ltr[i] || k[i] == RTL) continue;
    size_t j = i;
    while (j < n && !ltr[j] && k[j] != RTL) j++;
    bool join = i > 0 && ltr[i - 1] && j < n && ltr[j];
    for (size_t m = i; m < j; m++) ltr[m] = join;
    i = j - 1;
  }

  // 4. reverse the whole line, then restore the order inside each LTR block
  size_t len = 0;
  auto put = [&](size_t m, bool mirror) {
    if (len + bytes[m] >= outSize) return false;
    if (mirror && bytes[m] == 1) out[len++] = (char)mirrored(cp[m]);
    else for (size_t q = 0; q < bytes[m]; q++) out[len++] = in[at[m] + q];
    return true;
  };
  for (size_t i = n; i-- > 0;) {
    if (!ltr[i]) {
      if (!put(i, true)) break;
      continue;
    }
    size_t start = i;
    while (start > 0 && ltr[start - 1]) start--;
    bool full = false;
    for (size_t m = start; m <= i && !full; m++) full = !put(m, false);
    if (full) break;
    i = start;
  }
  out[len] = 0;
  return len;
}

}  // namespace bidi
