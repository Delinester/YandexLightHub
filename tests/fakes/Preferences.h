// In-memory flash for host tests. Survives reconstructing the History object.
#pragma once
#include <cstring>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
struct Preferences {
  static inline std::map<std::string, std::vector<unsigned char>> data;
  static inline bool fail = false;
  bool begin(const char*, bool) { return true; }
  bool isKey(const char *k) { return data.count(k); }
  size_t getBytes(const char *k, void *dest, size_t size) {
    if (data[k].size() != size) return 0;
    memcpy(dest, data[k].data(), size);
    return size;
  }
  size_t putBytes(const char *k, const void *src, size_t size) {
    if (fail) return 0;
    auto p = static_cast<const unsigned char *>(src);
    data[k].assign(p, p + size);
    return size;
  }
};
