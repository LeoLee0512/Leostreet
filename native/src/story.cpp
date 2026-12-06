#include "leostreet/engine.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr double kBreakAt = 1.0;

double clamp(double v, double lo, double hi) { return std::min(hi, std::max(lo, v)); }

double escalation_at(const LsStoryState& run, int step) {
  if (run.days <= 1) return 1.0;
  const double t = clamp((step - 1.0) / (run.days - 1.0), 0.0, 1.0);
  return (1.0 + run.escalation * std::pow(t, 1.6)) * run.esc_norm;
}

double rate_defence(const LsStoryRules& rules, double rate) {
  const double over = std::max(0.0, rate - rules.start_rate);
  const double room = std::max(0.01, rules.max_rate - rules.start_rate);
  const double cap = rules.rate_defence_cap > 0.0 ? rules.rate_defence_cap : 0.6;
  return clamp((over / room) * cap, 0.0, cap);
}

double rate_drag(const LsStoryRules& rules, double rate) {
  const double over = std::max(0.0, rate - rules.start_rate);
  const double k = rules.rate_drag_k > 0.0 ? rules.rate_drag_k : 0.25;
  return over * k;
}

}  // namespace

int ls_story_judge(const LsStoryState* run, const LsStoryRules* rules) {
  const bool peg = run->peg_broken != 0;
  switch (rules->objective) {
    case 1:
      return !peg && run->equity >= rules->equity_floor ? 1 : 0;
    case 2:
      return peg ? 1 : 0;
    case 3:
      return run->book / 100.0 - 1.0 >= rules->score_target ? 1 : 0;
    case 4:
      return run->book / 100.0 >= rules->score_target && (rules->defend_side == 0 || !peg) ? 1 : 0;
    case 5:
      return run->equity >= rules->score_target ? 1 : 0;
    default:
      return !peg && run->equity >= rules->equity_floor && run->pressure <= rules->contain_target ? 1 : 0;
  }
}

void ls_story_step(LsStoryState* run, const LsStoryRules* rules, const LsStoryOrders* orders,
                   int has_phase, double phase_pressure, double phase_shock, uint32_t* rng) {
  if (run->done) return;
  double noise = 0.0;
  uint32_t next = 0;
  ls_story_draw(*rng, 1, &noise, &next);
  *rng = next;
  const double tempo = run->tempo == 0.0 ? 1.0 : run->tempo;

  if (orders->set_rate) {
    const double wanted = clamp(orders->rate, rules->start_rate, rules->max_rate);
    if (std::abs(wanted - run->rate) > 1e-9) {
      run->rate = wanted;
      run->rate_high = std::max(run->rate_high, wanted);
    }
  }

  const double spend = std::max(0.0, std::min(orders->spend, run->reserves));
  if (spend > 0.0) {
    run->reserves -= spend;
    run->spent += spend;
  }
  const double equity_buy =
      rules->allow_equity ? std::max(0.0, std::min(orders->buy_equity, run->reserves)) : 0.0;
  if (equity_buy > 0.0) {
    run->reserves -= equity_buy;
    run->spent += equity_buy;
    const double pot = std::max(1.0, rules->reserve_pot);
    run->equity *= 1.0 + (equity_buy / pot) * 1.15;
  }

  if (orders->pledge && rules->allow_pledge && !run->pledged) {
    run->pledged = 1;
    const double pot = std::max(1.0, rules->reserve_pot);
    const double backing = run->reserves / pot;
    if (backing >= 0.32 && run->credibility >= 0.5) {
      run->pressure = std::max(0.0, run->pressure * 0.55);
      run->credibility = clamp(run->credibility + 0.05, 0.0, 1.0);
      run->equity *= 1.05;
    } else {
      run->pressure += 0.18;
      run->credibility = clamp(run->credibility - 0.25, 0.0, 1.0);
    }
  }

  int halted = run->market_halted;
  if (!halted && orders->halt && rules->allow_halt && run->halts < 2 && !run->peg_broken) {
    halted = 1;
    run->halts += 1;
    run->credibility = clamp(run->credibility - 0.2, 0.0, 1.0);
    run->carry_over += 0.55;
  }
  run->market_halted = 0;

  const double eq_open = run->equity;
  const double carry = halted ? 1.0 : 1.0 + run->carry_over;
  if (!halted) run->carry_over = 0.0;
  const double doubt = 1.0 + (1.0 - run->credibility) * 0.35;
  const double scripted = has_phase ? phase_pressure * (phase_pressure > 0.0 ? run->wave_scale : 1.0) : run->drift;
  const double raw = halted ? 0.0 : scripted * escalation_at(*run, run->day) + (noise - 0.5) * 0.05 * tempo;
  const double rated = rules->rate_ratchets ? std::max(run->rate, run->rate_high) : run->rate;
  const double resist = rate_defence(*rules, rated);
  const double wave = raw > 0.0 ? raw * (1.0 - resist) * carry * doubt * (1.0 - run->assist) : raw;
  const double pot = std::max(1.0, rules->reserve_pot);
  const double efficiency = rules->reserve_efficiency > 0.0 ? rules->reserve_efficiency : 0.55;
  const double buyback = (spend / pot) * efficiency;
  const double before = run->pressure;
  run->pressure = std::max(0.0, run->pressure + wave - buyback);

  const double drag = halted ? 0.0 : rate_drag(*rules, run->rate) * tempo + (has_phase ? phase_shock : 0.0) * run->shock_scale;
  run->equity = std::max(5.0, run->equity * (1.0 - drag) * (1.0 + (noise - 0.5) * 0.02 * tempo));

  if (!run->peg_broken && run->pressure >= kBreakAt) {
    run->peg_broken = 1;
    run->spot = rules->peg_rate * (1.0 + std::max(0.22, rules->band * 1.6));
    if (!rules->ends_on_break) run->equity *= 1.0 + (rules->break_relief > 0.0 ? rules->break_relief : 0.12);
  } else if (run->peg_broken) {
    run->spot *= 1.0 + 0.05 * noise;
  } else {
    run->spot = rules->peg_rate * (1.0 + rules->band * clamp(run->pressure, 0.0, 1.0) * 0.9);
  }

  const double ccy_move = run->peg_broken && before < kBreakAt ? 0.22 : run->peg_broken ? 0.05 * noise : 0.0;
  const double eq_move = run->equity / std::max(1e-6, eq_open) - 1.0;
  run->book *= 1.0 + run->short_ccy * ccy_move;
  run->book *= 1.0 - run->short_equity * eq_move;
  if (run->short_equity < 0.2) run->book *= 1.0 + eq_move * 0.8;
  run->book = std::max(1.0, run->book);
  if (run->peg_broken && !rules->ends_on_break) run->pressure = std::min(run->pressure, kBreakAt);

  run->day += 1;
  if (run->day > run->days || (run->peg_broken && rules->ends_on_break)) {
    run->done = 1;
    run->won = ls_story_judge(run, rules);
  }
}
