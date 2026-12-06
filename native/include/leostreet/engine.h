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
 * Advances `weeks` (1..520). If an event fires, the passive answer that does
 * not require a national focus is applied before the next week. */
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
  int event_index;
  double bank;
  double reserves;
} LsWeekSnap;

int ls_sandbox_preview(int player, uint32_t seed, int weeks, LsWeekSnap* out);

/* Same run, but buys one national focus the first week it is affordable.
 * Focuses, in tree order: 0 independence, 1 targeting, 2 transparency,
 * 3 guidance, 4 qeTools, 5 depositInsurance, 6 bagehot, 7 macroprudential,
 * 8 bankReform, 9 reserveBuild, 10 floating, 11 fiscalRule, 12 yieldCurve,
 * 13 stressTests, 14 swapLines, 15 intlCoop. Pass -1 to buy none. */
int ls_sandbox_preview_focus(int player, uint32_t seed, int weeks, int focus, LsWeekSnap* out);

/* One story decision. Content (phases, scenario knobs) stays with the caller.
 * `phase_pressure` is used only when `has_phase` is non-zero. */
typedef struct LsStoryState {
  int day;
  int days;
  double pressure;
  double equity;
  double reserves;
  double spent;
  double rate;
  double rate_high;
  double spot;
  double book;
  double credibility;
  double carry_over;
  double drift;
  double wave_scale;
  double shock_scale;
  double esc_norm;
  double escalation;
  double tempo;
  double short_ccy;
  double short_equity;
  double assist;
  int peg_broken;
  int market_halted;
  int halts;
  int pledged;
  int done;
  int won;
} LsStoryState;

typedef struct LsStoryRules {
  double start_rate;
  double max_rate;
  double peg_rate;
  double band;
  double reserve_efficiency;
  double rate_defence_cap;
  double rate_drag_k;
  double reserve_pot;
  double break_relief;
  int rate_ratchets;
  int allow_halt;
  int allow_pledge;
  int allow_equity;
  int ends_on_break;
  double equity_floor;
  double contain_target;
  /* 0 contain, 1 hold the line, 2 break the line, 3 profit, 4 survive, 5 revive. */
  int objective;
  int defend_side;
  double score_target;
} LsStoryRules;

typedef struct LsStoryOrders {
  double spend;
  double rate;
  double buy_equity;
  int set_rate;
  int pledge;
  int halt;
} LsStoryOrders;

void ls_story_step(LsStoryState* run, const LsStoryRules* rules, const LsStoryOrders* orders,
                   int has_phase, double phase_pressure, double phase_shock, uint32_t* rng);

/* 1 if this state meets the seat's objective. Does not advance the day. */
int ls_story_judge(const LsStoryState* run, const LsStoryRules* rules);

#ifdef __cplusplus
}
#endif

#endif
