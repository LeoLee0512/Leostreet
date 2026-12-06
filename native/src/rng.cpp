#include "leostreet/engine.h"

#include <stdint.h>

namespace {

int32_t as_i32(uint32_t u) { return static_cast<int32_t>(u); }

uint32_t as_u32(int32_t i) { return static_cast<uint32_t>(i); }

int32_t imul(int32_t a, int32_t b) {
  return static_cast<int32_t>(static_cast<int64_t>(a) * static_cast<int64_t>(b));
}

int32_t wrap_add(int32_t a, uint32_t b) {
  return as_i32(as_u32(a) + b);
}

}  // namespace

double ls_rng_next(uint32_t* state) {
  int32_t a = wrap_add(as_i32(*state), 0x6d2b79f5u);
  int32_t t = imul(a ^ as_i32(as_u32(a) >> 15), 1 | a);
  int32_t mixed = imul(t ^ as_i32(as_u32(t) >> 7), 61 | t);
  t = wrap_add(t, static_cast<uint32_t>(mixed)) ^ t;
  *state = as_u32(a);
  const uint32_t bits = as_u32(t) ^ (as_u32(t) >> 14);
  return static_cast<double>(bits) / 4294967296.0;
}

void ls_story_draw(uint32_t state, uint32_t seed, double* value, uint32_t* next) {
  uint32_t base = state != 0 ? state : (seed != 0 ? seed : 1u);
  *value = ls_rng_next(&base);
  const int32_t stepped = imul(as_i32(state != 0 ? state : (seed != 0 ? seed : 1u)), 1664525);
  *next = as_u32(wrap_add(stepped, 1013904223u));
}
