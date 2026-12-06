#ifndef LEOSTREET_ENGINE_H
#define LEOSTREET_ENGINE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Story and sandbox share this generator. `state` is the uint32 bit pattern
 * of the JavaScript integer, and the return value is in [0, 1). */
double ls_rng_next(uint32_t* state);

/* One story draw. `next` is the LCG state, not the generator state above. */
void ls_story_draw(uint32_t state, uint32_t seed, double* value, uint32_t* next);

/* Hidden tabs and stalls longer than two game-weeks contribute no time. */
double ls_sandbox_frame_ms(double elapsed_ms, double per_week_ms, int hidden);

/* Unpaused resume catch-up, capped at 15 minutes. */
double ls_resume_catchup_seconds(double saved_at_ms, double now_ms, int paused);

/* Sell the currency by one intervention. Returns 0, or -1 at the floor.
 * `fx` stays inside [20, 250]. */
int ls_fx_sell(double* fx);

/* Players: 0 velden, 1 lion, 2 nordlan, 3 dawei, 4 serein, 5 ramona.
 * Weeks must be 1..3. Later weeks need the event catalogue, which is still
 * content outside this library, so those calls are refused. */
typedef struct LsWeekSnap {
  int week;
  uint32_t rng;
  double rate;
  double pi;
  double fx;
  double u;
  double gap;
  double trust;
  double loss;
  double points;
  double approval;
} LsWeekSnap;

int ls_sandbox_preview(int player, uint32_t seed, int weeks, LsWeekSnap* out);

#ifdef __cplusplus
}
#endif

#endif
