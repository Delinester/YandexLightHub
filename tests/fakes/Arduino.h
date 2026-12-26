#pragma once
#include <cmath>
#include <cstdint>
#include <cstdlib>
using std::isfinite;
inline uint64_t ms = 0;
inline uint32_t millis() { return static_cast<uint32_t>(ms); }
