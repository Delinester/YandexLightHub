// translit.cpp
#include <Arduino.h>
#include "translit.h"
#include "config.h"

static const char *const CYR[32] = {
  "a", "b", "v", "g", "d", "e", "zh", "z", "i", "y", "k", "l", "m", "n", "o", "p",
  "r", "s", "t", "u", "f", "kh", "ts", "ch", "sh", "shch", "", "y", "", "e", "yu", "ya"};

static void appendStr(char *dst, size_t n, size_t &len, const char *s, bool upper) {
  for (size_t i = 0; s[i] && len + 1 < n; i++) {
    char ch = s[i];
    if (upper && i == 0) ch = toupper(ch);
    dst[len++] = ch;
  }
  dst[len] = 0;
}

// Yandex names are usually Cyrillic; the display fonts are Latin only.
void makeLabel(const char *utf8, char *out, size_t n) {
  for (const NameOverride *o = NAME_OVERRIDES; o->yandexName; o++)
    if (!strcmp(o->yandexName, utf8)) { strlcpy(out, o->label, n); return; }
  size_t len = 0;
  out[0] = 0;
  const uint8_t *p = (const uint8_t *)utf8;
  while (*p && len + 1 < n) {
    uint32_t cp; int extra;
    if (*p < 0x80)                { cp = *p;        extra = 0; }
    else if ((*p & 0xE0) == 0xC0) { cp = *p & 0x1F; extra = 1; }
    else if ((*p & 0xF0) == 0xE0) { cp = *p & 0x0F; extra = 2; }
    else if ((*p & 0xF8) == 0xF0) { cp = *p & 0x07; extra = 3; }
    else { p++; continue; }
    p++;
    for (int i = 0; i < extra && (*p & 0xC0) == 0x80; i++) cp = (cp << 6) | (*p++ & 0x3F);

    const char *rep = nullptr;
    bool up = false;
    char one[2] = {0, 0};
    if (cp >= 0x20 && cp < 0x7F)      { one[0] = (char)cp; rep = one; }
    else if (cp >= 0x410 && cp <= 0x42F) { rep = CYR[cp - 0x410]; up = true; }
    else if (cp >= 0x430 && cp <= 0x44F)   rep = CYR[cp - 0x430];
    else if (cp == 0x401) { rep = "yo"; up = true; } else if (cp == 0x451) rep = "yo";
    else if (cp == 0x40E) { rep = "o'"; up = true; } else if (cp == 0x45E) rep = "o'";  // Uzbek
    else if (cp == 0x49A) { rep = "q";  up = true; } else if (cp == 0x49B) rep = "q";
    else if (cp == 0x492) { rep = "g'"; up = true; } else if (cp == 0x493) rep = "g'";
    else if (cp == 0x4B2) { rep = "h";  up = true; } else if (cp == 0x4B3) rep = "h";
    else if (cp == 0x2BB || cp == 0x2BC || cp == 0x2018 || cp == 0x2019) rep = "'";
    if (rep) appendStr(out, n, len, rep, up);
  }
  if (!out[0]) strlcpy(out, "Lamp", n);
}
