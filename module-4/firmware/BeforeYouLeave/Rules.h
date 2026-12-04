#pragma once
#include <stdint.h>
struct Forecast {
  float cold;
  int rain;
  float uv;
  bool storm;
  bool sunny;
};
inline uint8_t recommend(const Forecast &f) {
  uint8_t mask = 0;
  if (f.cold < 15)
    mask |= 1;
  if (f.cold < 8)
    mask |= 2;
  if (f.rain >= 40 && !f.storm)
    mask |= 4;
  if (f.uv >= 3)
    mask |= 8;
  if (f.uv >= 3 || f.sunny)
    mask |= 16;
  return mask;
}
