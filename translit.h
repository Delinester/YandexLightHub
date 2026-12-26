// translit.h - turn Yandex device names into something the Latin-only font can show
#pragma once
#include <stddef.h>

// Applies NAME_OVERRIDES from config.h, otherwise transliterates Cyrillic
// (Russian + Uzbek letters) to Latin. Result is always NUL-terminated.
void makeLabel(const char *utf8, char *out, size_t n);
