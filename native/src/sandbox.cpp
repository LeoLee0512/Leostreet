#include "leostreet/engine.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {

constexpr double kWeek = 1.0 / 52.0;
constexpr double kPi = 3.141592653589793;
constexpr int kCountries = 6;

enum Country { Velden, Lion, Nordlan, Dawei, Serein, Ramona };

struct Profile {
  double weight;
  double pi_star;
  double r_star;
  double u_star;
  double g_star;
  double openness;
  double passthrough;
  double rrr_base;
  double deficit_norm;
};

struct Macro {
  double rate = 0;
  double rrr = 0;
  double qe = 0;
  double qe_pace = 0;
  double pi = 0;
  double pi_e = 0;
  double gap = 0;
  double u = 0;
  double growth = 0;
  double fx = 100;
  double fx_yoy = 0;
  double reserves = 0;
  double debt = 0;
  double deficit = 0;
  double credit = 6;
  double bubble = 0;
  double bank = 0;
  double equity = 100;
  double trust = 0;
  double stance = 0;
  double demand = 0;
  double supply = 0;
};

struct Game {
  Country player = Lion;
  uint32_t rng = 1;
  int week = 0;
  double points = 40;
  double approval = 60;
  double pressure = 35;
  double loss = 0;
  int low_approval_weeks = 0;
  int crises = 0;
  bool capital_controls = false;
  bool macro_cap = false;
  bool focus_done[16]{};
  int focus_active = -1;
  int focus_left = 0;
  int cooldown[41]{};
  int pending_event = -1;
  std::array<Macro, kCountries> countries{};
  std::vector<double> rate_log;
};

constexpr std::array<Profile, kCountries> kProfiles{{
    {0.8, 2, 1, 4.5, 1.8, 0.55, 0.12, 3, 1},
    {2.4, 2, 1.5, 5, 2.2, 0.35, 0.15, 5, 3},
    {0.7, 2, 1.2, 5.5, 1.9, 0.6, 0.2, 4, 2},
    {1.8, 2, 1.3, 5, 2, 0.5, 0.12, 4, 3},
    {0.5, 2, 1.5, 7, 1.4, 0.75, 0.3, 5, 4},
    {0.9, 3, 2.5, 6.5, 3.8, 0.45, 0.35, 8, 4},
}};

double clamp(double v, double lo, double hi) { return std::min(hi, std::max(lo, v)); }

double next_random(Game& g) {
  return ls_rng_next(&g.rng);
}

double gauss(Game& g) {
  const double u = std::max(1e-9, next_random(g));
  return std::sqrt(-2.0 * std::log(u)) * std::cos(2.0 * kPi * next_random(g));
}

Macro initial_macro(Country id) {
  struct Start {
    double rate, pi, pi_e, gap, u, trust, debt, deficit, reserves, bubble, bank;
  };
  constexpr Start starts[kCountries] = {
      {2.5, 2.3, 2.1, 0.3, 4.4, 78, 45, 1, 18, 0.2, 0.95},
      {2.5, 3.4, 2.8, 1.4, 4.4, 60, 72, 3.5, 10, 0.45, 0.85},
      {1.75, 0.4, 1.2, -2.4, 7.2, 62, 40, 3, 22, 0.1, 0.9},
      {1.5, 2.4, 2.2, 1, 4.6, 58, 88, 4, 8, 0.62, 0.7},
      {3.5, 4.2, 3.8, -0.8, 8.4, 44, 122, 5, 6, 0.3, 0.72},
      {13.5, 11.5, 10.5, 0.5, 6.2, 28, 58, 5, 7, 0.35, 0.74},
  };
  const Profile& p = kProfiles[id];
  const Start& s = starts[id];
  Macro m;
  m.rate = s.rate;
  m.rrr = p.rrr_base;
  m.pi = s.pi;
  m.pi_e = s.pi_e;
  m.gap = s.gap;
  m.u = s.u;
  m.growth = p.g_star;
  m.reserves = s.reserves;
  m.debt = s.debt;
  m.deficit = s.deficit;
  m.bubble = s.bubble;
  m.bank = s.bank;
  m.trust = s.trust;
  m.stance = s.rate - s.pi_e - p.r_star;
  return m;
}

struct World {
  double rate, pi, gap;
};

World world_of(const Game& g, int except) {
  double w = 0;
  World acc{0, 0, 0};
  for (int id = 0; id < kCountries; ++id) {
    if (id == except) continue;
    const double k = kProfiles[id].weight;
    acc.rate += g.countries[id].rate * k;
    acc.pi += g.countries[id].pi * k;
    acc.gap += g.countries[id].gap * k;
    w += k;
  }
  return {acc.rate / w, acc.pi / w, acc.gap / w};
}

bool has_focus(const Game& g, int id) { return id >= 0 && id < 16 && g.focus_done[id]; }

struct FocusDef {
  int cost;
  int weeks;
  int req0;
  int req1;
};

constexpr FocusDef kFocus[16] = {
    {80, 20, -1, -1}, {60, 16, 0, -1},  {40, 8, 1, -1},   {50, 10, 1, -1},
    {70, 16, 0, -1},  {60, 14, -1, -1}, {50, 10, 5, -1},  {70, 18, 5, -1},
    {90, 24, 7, 6},   {50, 12, -1, -1}, {60, 14, -1, -1}, {70, 18, 0, -1},
    {60, 12, 4, -1},  {60, 14, 8, -1},  {80, 20, 9, -1},  {80, 18, 14, -1},
};

bool try_buy_focus(Game& g, int id) {
  if (id < 0 || id >= 16 || g.focus_active >= 0 || g.focus_done[id]) return false;
  const FocusDef& node = kFocus[id];
  if ((node.req0 >= 0 && !g.focus_done[node.req0]) || (node.req1 >= 0 && !g.focus_done[node.req1])) return false;
  if (g.points < node.cost) return false;
  g.points -= node.cost;
  g.focus_active = id;
  g.focus_left = node.weeks;
  return true;
}

double risk_premium(const Game& g, int id) {
  const Macro& m = g.countries[id];
  double r = std::max(0.0, (m.debt - 90.0) / 40.0) + ((100.0 - m.trust) / 100.0) * 0.9 +
             (m.reserves < 5.0 ? (5.0 - m.reserves) * 0.25 : 0.0) +
             (m.bank < 0.6 ? (0.6 - m.bank) * 3.0 : 0.0);
  if (id == static_cast<int>(g.player) && has_focus(g, 10)) r -= 0.2;
  if (id == static_cast<int>(g.player) && g.capital_controls) r *= 0.5;
  return std::max(0.0, r);
}

void step_country(Game& g, int id, World world) {
  const Profile& p = kProfiles[id];
  Macro& m = g.countries[id];
  const bool mine = id == static_cast<int>(g.player);
  const double risk = risk_premium(g, id);

  m.demand = m.demand * 0.97 + gauss(g) * 0.12;
  m.supply = m.supply * 0.95 + gauss(g) * 0.05;

  double ease = m.qe * 0.06 * (mine && has_focus(g, 12) ? 1.5 : 1.0);
  const double rrr_tight = (m.rrr - p.rrr_base) * 0.15;
  const double target = m.rate - m.pi_e - p.r_star - ease + rrr_tight + risk * 0.4;
  m.stance += (target - m.stance) * kWeek * 2.2;

  const double fiscal = (m.deficit - p.deficit_norm) * 0.3;
  const double external = p.openness * (0.5 * world.gap - 0.05 * (m.fx - 100.0));
  const double wealth = ((m.equity - 100.0) / 100.0) * 0.6;
  const double bank_drag = m.bank < 0.6 ? (0.6 - m.bank) * 8.0 : 0.0;
  const double controls = mine && g.capital_controls ? 0.3 : 0.0;
  const double before = m.gap;
  m.gap += kWeek * (-0.9 * m.gap - 1.1 * m.stance + fiscal + external + wealth + m.demand * 3.0 -
                    bank_drag - controls);
  m.gap = clamp(m.gap, -15.0, 10.0);
  m.growth += (p.g_star + (m.gap - before) / kWeek - m.growth) * kWeek * 6.0;

  const double pass = p.passthrough * (mine && has_focus(g, 10) ? 0.7 : 1.0);
  const double imported = clamp(-m.fx_yoy * pass, -3.0, 6.0);
  const double pi_target = m.pi_e + 0.35 * m.gap + imported + m.supply * 4.0;
  m.pi += (pi_target - m.pi) * kWeek * 1.4;
  double anchor = (m.trust / 100.0) * 0.9;
  if (mine && has_focus(g, 1)) anchor = std::min(0.95, anchor + 0.08);
  m.pi_e += (anchor * p.pi_star + (1.0 - anchor) * m.pi - m.pi_e) * kWeek * 1.1;
  m.u += (p.u_star - 0.45 * m.gap - m.u) * kWeek * 3.0;
  m.u = clamp(m.u, 1.0, 35.0);

  const double real_diff = m.rate - m.pi - (world.rate - world.pi);
  const double fx_target = 100.0 * (1.0 + 0.04 * real_diff - 0.07 * risk - 0.01 * (m.pi - world.pi));
  const double vol = (mine && g.capital_controls ? 0.4 : 1.0) * (0.6 + risk * 0.4);
  const double fx_before = m.fx;
  m.fx += (fx_target - m.fx) * kWeek * 3.0 + gauss(g) * vol * 0.12;
  m.fx = clamp(m.fx, 20.0, 250.0);
  const double weekly_pct = fx_before > 0.0 ? ((m.fx - fx_before) / fx_before) * 100.0 : 0.0;
  m.fx_yoy += (weekly_pct * 52.0 - m.fx_yoy) * kWeek * 2.0;
  m.reserves += kWeek * (-0.3 * p.openness * m.gap + (mine && has_focus(g, 9) ? 1.0 : 0.0));
  m.reserves = std::max(0.0, m.reserves);

  const double cap = mine && g.macro_cap ? 3.0 : 0.0;
  const double credit_target = 6.0 - 3.0 * m.stance + 2.0 * m.bubble - rrr_tight * 4.0 - cap;
  m.credit += (credit_target - m.credit) * kWeek * 2.0;
  const double reform = mine && has_focus(g, 8) ? 0.6 : 1.0;
  m.bubble += kWeek * (0.12 * reform * ((m.credit - 6.0) / 6.0) - 0.25 * m.bubble * std::max(0.0, m.stance) * 0.5 -
                       0.04 * m.bubble);
  m.bubble = clamp(m.bubble, 0.0, 1.0);
  const double equity_target = 100.0 * (1.0 + m.bubble * 0.6 + m.gap * 0.03 - m.stance * 0.05);
  m.equity += (equity_target - m.equity) * kWeek * 4.0 + gauss(g) * 0.8;
  m.equity = std::max(10.0, m.equity);
  const double heal = 0.25 + (mine && has_focus(g, 5) ? 0.1 : 0.0) + (mine && has_focus(g, 13) ? 0.1 : 0.0);
  m.bank += kWeek * heal * (1.0 - m.bank);
  if (mine && g.rate_log.size() > 26) {
    const double climb = m.rate - g.rate_log[g.rate_log.size() - 27];
    if (climb > 2.0) m.bank -= kWeek * (climb - 2.0) * 0.15;
  }
  if (mine && has_focus(g, 8)) m.bank = std::max(m.bank, 0.35);
  m.bank = clamp(m.bank, 0.05, 1.0);

  const double deficit_target = p.deficit_norm - (mine && has_focus(g, 11) ? 1.0 : 0.0);
  m.deficit += (deficit_target - 0.5 * m.gap - m.deficit) * kWeek * 1.5;
  m.debt += kWeek * (m.deficit + (m.debt * (m.rate + risk - m.pi - m.growth)) / 100.0);
  m.debt = clamp(m.debt, 0.0, 400.0);
  m.qe = std::max(0.0, m.qe + m.qe_pace * kWeek);
  if (m.qe == 0.0 && m.qe_pace < 0.0) m.qe_pace = 0.0;

  if (mine) {
    double trust_target =
        45.0 + 30.0 * (1.0 - std::min(1.0, std::abs(m.pi_e - p.pi_star) / 3.0)) +
        15.0 * (1.0 - std::min(1.0, std::abs(m.pi - p.pi_star) / 4.0));
    if (has_focus(g, 0)) trust_target += 8.0;
    if (has_focus(g, 1)) trust_target += 6.0;
    m.trust += (trust_target - m.trust) * kWeek * 0.8;
    m.trust = clamp(m.trust, 0.0, 100.0);
  } else {
    m.trust += (55.0 + 25.0 * (1.0 - std::min(1.0, std::abs(m.pi - p.pi_star) / 4.0)) - m.trust) * kWeek * 0.5;
  }
}

void burst(Game& g, int id) {
  Macro& m = g.countries[id];
  m.bank -= 0.35 * m.bubble;
  m.equity *= 1.0 - 0.35 * m.bubble;
  m.demand -= 0.4 * m.bubble;
  m.bubble *= 0.3;
}

void ai_policy(Game& g, int id) {
  const Profile& p = kProfiles[id];
  Macro& m = g.countries[id];
  if (g.week % 6 == 0) {
    const double taylor = p.r_star + m.pi + 0.5 * (m.pi - p.pi_star) + 0.5 * m.gap;
    const double move = clamp(std::floor(((taylor - m.rate) * 4.0) + 0.5) / 4.0, -0.5, 0.5);
    m.rate = clamp(m.rate + move, 0.0, 30.0);
    m.qe_pace = m.rate <= 0.25 && m.pi < p.pi_star - 1.0 ? 3.0 : m.qe > 0.0 && m.pi > p.pi_star ? -2.0 : 0.0;
  }
  if (m.bank < 0.45) {
    m.bank += 0.25;
    m.debt += 3.0;
  }
  if (m.bubble > 0.55 && m.stance > 0.3 && next_random(g) < 0.015) burst(g, id);
}

void politics(Game& g) {
  const Profile& p = kProfiles[g.player];
  Macro& m = g.countries[g.player];
  const bool election_year = (g.week / 52) % 4 == 3;
  const double approval_target = 72.0 - 6.0 * std::abs(m.pi - p.pi_star) - 5.0 * std::max(0.0, m.u - p.u_star) -
                                 (m.bank < 0.5 ? 10.0 : 0.0) - (m.growth < 0.0 ? 6.0 : 0.0);
  g.approval += (clamp(approval_target, 0.0, 100.0) - g.approval) * kWeek * 3.0;
  double pressure_target = 28.0 + 8.0 * std::max(0.0, m.u - p.u_star) +
                           6.0 * std::max(0.0, m.rate - (p.r_star + p.pi_star)) + (election_year ? 15.0 : 0.0) +
                           std::max(0.0, m.debt - 90.0) * 0.2;
  if (has_focus(g, 0)) pressure_target -= 20.0;
  if (has_focus(g, 11)) pressure_target -= 5.0;
  g.pressure += (clamp(pressure_target, 0.0, 100.0) - g.pressure) * kWeek * 3.0;
  g.points += 0.6 + (m.trust / 100.0) * 0.8 + (has_focus(g, 2) ? 0.3 : 0.0);
  g.points = std::min(999.0, g.points);
  if (g.focus_active >= 0) {
    g.focus_left -= 1;
    if (g.focus_left <= 0) {
      g.focus_done[g.focus_active] = true;
      g.focus_active = -1;
    }
  }
  g.low_approval_weeks = g.approval < 20.0 && g.pressure > 80.0 ? g.low_approval_weeks + 1 : 0;
}

Game create_game(Country player, uint32_t seed) {
  Game g;
  g.player = player;
  g.rng = seed == 0 ? 1u : seed;
  for (int id = 0; id < kCountries; ++id) g.countries[id] = initial_macro(static_cast<Country>(id));
  g.rate_log.push_back(g.countries[player].rate);
  return g;
}

constexpr int kEvents = 41;
constexpr bool kCommodity[kCountries] = {false, false, true, false, false, false};

int sick_neighbour(const Game& g) {
  for (int id = 0; id < kCountries; ++id) {
    if (id != static_cast<int>(g.player) && g.countries[id].bank < 0.45) return id;
  }
  return -1;
}

void sway(Game& g, double trust, double approval, double pressure, double points) {
  Macro& m = g.countries[g.player];
  if (trust != 0.0) m.trust = clamp(m.trust + trust, 0.0, 100.0);
  if (approval != 0.0) g.approval = clamp(g.approval + approval, 0.0, 100.0);
  if (pressure != 0.0) g.pressure = clamp(g.pressure + pressure, 0.0, 100.0);
  if (points != 0.0) g.points = std::max(0.0, g.points + points);
}

bool roll(Game& g, int index, bool when, double chance, int cooldown) {
  if (g.cooldown[index] > g.week || !when) return false;
  if (next_random(g) >= chance) return false;
  g.cooldown[index] = g.week + cooldown;
  g.pending_event = index;
  return true;
}

void on_fire(Game& g) {
  Macro& m = g.countries[g.player];
  switch (g.pending_event) {
    case 0:
    case 1:
      g.crises += 1;
      break;
    case 14:
      for (int id = 0; id < kCountries; ++id) {
        g.countries[id].supply += 0.5;
        g.countries[id].demand += kCommodity[id] ? 0.35 : -0.2;
      }
      break;
    case 17:
      m.deficit += 2.5;
      break;
    case 8:
      m.demand -= 0.25;
      break;
    case 18:
      m.supply -= 0.3;
      m.demand += 0.2;
      m.bubble = clamp(m.bubble + 0.1, 0.0, 1.0);
      break;
    case 19: {
      const int big = g.player == Dawei ? Lion : Dawei;
      g.countries[big].rate += 1.5;
      if (static_cast<int>(g.player) != big) m.fx -= 3.0 * kProfiles[g.player].openness * 2.0;
      break;
    }
    case 22:
      for (int id = 0; id < kCountries; ++id) g.countries[id].fx += (next_random(g) - 0.5) * 10.0;
      break;
    case 24:
      for (int id = 0; id < kCountries; ++id) {
        g.countries[id].pi_e += 0.4;
        g.countries[id].demand += 0.15;
      }
      g.countries[Nordlan].reserves += 4.0;
      break;
    case 25:
      sway(g, 0, 0, 15, 0);
      break;
    case 26:
      m.bank = clamp(m.bank - 0.08, 0.05, 1.0);
      sway(g, -4, 0, 0, 0);
      break;
    case 27:
      m.demand -= 0.8;
      m.fx -= 6.0;
      break;
    case 28:
      m.demand -= 0.6;
      m.deficit += 1.5;
      m.fx -= 3.0;
      break;
    case 30:
      m.fx -= 4.0;
      sway(g, -6, 0, 0, 0);
      break;
    case 31:
      m.supply += 0.15;
      break;
    case 32:
      m.supply -= 0.3;
      break;
    case 33:
      m.demand -= 0.3;
      m.supply += 0.2;
      break;
    case 34:
      sway(g, has_focus(g, 2) ? -3.0 : -6.0, 0, 0, 0);
      m.pi_e += 0.3;
      break;
    case 35:
      sway(g, has_focus(g, 2) ? -1.0 : -3.0, 0, 0, 0);
      m.fx -= 1.0;
      break;
    case 36:
      m.demand += 0.3;
      m.supply -= 0.15;
      break;
    case 37:
      m.u += 0.6;
      m.demand += 0.2;
      m.supply -= 0.1;
      break;
    case 38:
      m.bubble = clamp(m.bubble + 0.05, 0.0, 1.0);
      sway(g, -2, 0, 0, 0);
      break;
    case 39:
      m.demand -= 0.5;
      m.supply += 0.2;
      break;
    case 9:
      m.bank -= 0.15;
      m.demand -= 0.5;
      break;
    case 10:
      for (int id = 0; id < kCountries; ++id) {
        g.countries[id].demand -= 2.2;
        g.countries[id].supply += 0.5;
      }
      break;
    case 11:
      m.demand -= 0.8;
      m.supply += 0.8;
      m.bank -= 0.1;
      m.deficit += 3.0;
      break;
    case 12:
      m.deficit += 5.0;
      m.supply += 0.5;
      m.fx -= 5.0;
      sway(g, 0, 0, 20, 0);
      break;
    case 13:
      for (int id = 0; id < kCountries; ++id) {
        g.countries[id].supply += 1.0;
        g.countries[id].demand -= 0.5;
      }
      break;
    default:
      break;
  }
}

void resolve_passive(Game& g) {
  Macro& m = g.countries[g.player];
  switch (g.pending_event) {
    case 0:
      m.bank -= 0.1;
      m.demand -= 0.6;
      g.approval -= 12.0;
      m.trust += 4.0;
      m.bank = clamp(m.bank, 0.05, 1.0);
      break;
    case 1:
      g.capital_controls = true;
      m.trust = clamp(m.trust - 6.0, 0.0, 100.0);
      break;
    case 2:
      m.pi_e += 3.0;
      break;
    case 3:
      m.bank -= 0.25;
      m.demand -= 1.4;
      m.equity *= 0.75;
      g.crises += 1;
      sway(g, 0, -12, 0, 0);
      m.bank = clamp(m.bank, 0.05, 1.0);
      break;
    case 4:
      g.pressure = clamp(g.pressure - 15.0, 0.0, 100.0);
      m.trust = clamp(m.trust - 3.0, 0.0, 100.0);
      g.points = std::max(0.0, g.points - 10.0);
      break;
    case 5:
      m.pi_e += 1.0;
      sway(g, -8, 0, -15, 0);
      break;
    case 6:
      m.demand -= 0.5;
      sway(g, 0, 0, 15, 0);
      break;
    case 7:
      m.trust += 4.0;
      g.pressure += 15.0;
      m.trust = clamp(m.trust, 0.0, 100.0);
      g.pressure = clamp(g.pressure, 0.0, 100.0);
      break;
    case 8:
      m.demand -= 0.15;
      break;
    case 9:
      m.bank += 0.1;
      sway(g, 0, -5, 0, 0);
      m.bank = clamp(m.bank, 0.05, 1.0);
      break;
    case 10:
      sway(g, 0, -10, 0, 0);
      break;
    case 11:
      m.rate = std::max(0.0, m.rate - 1.0);
      break;
    case 12:
      m.qe += 5.0;
      m.rate += 1.0;
      break;
    case 13:
      m.rate += 1.0;
      break;
    case 14:
      m.rate = std::max(0.0, m.rate - 0.5);
      m.pi_e += 0.5;
      break;
    case 15:
      g.approval += 3.0;
      m.bubble = clamp(m.bubble + 0.05, 0.0, 1.0);
      break;
    case 16:
      m.pi_e -= 0.2;
      break;
    case 17:
      m.qe += 5.0;
      m.debt -= 5.0;
      m.pi_e += 1.0;
      m.trust = clamp(m.trust - 10.0, 0.0, 100.0);
      break;
    case 18:
      m.rate += 0.25;
      m.bubble = clamp(m.bubble - 0.08, 0.0, 1.0);
      break;
    case 19:
      if (m.reserves >= 2.0) {
        m.reserves -= 2.0;
        m.fx += 3.0;
      }
      break;
    case 20:
      m.demand -= 0.4;
      sway(g, 2, 0, 0, 0);
      break;
    case 21:
      m.bank -= 0.2;
      m.equity *= 0.85;
      g.crises += 1;
      m.bank = clamp(m.bank, 0.05, 1.0);
      break;
    case 22:
      m.reserves = std::max(0.0, m.reserves - 3.0);
      m.fx = 100.0;
      sway(g, 2, 0, 0, 0);
      break;
    case 23:
      m.bubble = clamp(m.bubble + 0.08, 0.0, 1.0);
      break;
    case 24:
      sway(g, 0, 3, 0, 0);
      break;
    case 25:
      sway(g, 3, 0, 5, 0);
      break;
    case 26:
      sway(g, 0, -3, 0, 0);
      break;
    case 27:
      m.reserves = std::max(0.0, m.reserves - 2.0);
      m.fx += 3.0;
      break;
    case 28:
      m.reserves = std::max(0.0, m.reserves - 1.0);
      break;
    case 29:
      m.pi_e += 1.5;
      break;
    case 30:
      m.reserves = std::max(0.0, m.reserves - 2.0);
      m.bank = clamp(m.bank + 0.05, 0.05, 1.0);
      break;
    case 31:
      m.pi_e += 0.5;
      break;
    case 32:
      m.rate = std::max(0.0, m.rate - 0.25);
      break;
    case 33:
      m.bank = clamp(m.bank - 0.08, 0.05, 1.0);
      break;
    case 34:
      if (next_random(g) < 0.5) sway(g, -10, 0, 0, 0);
      break;
    case 36:
      m.rate += 0.25;
      m.bubble = clamp(m.bubble - 0.04, 0.0, 1.0);
      break;
    case 37:
      m.rate = std::max(0.0, m.rate - 0.25);
      break;
    case 38:
      m.bubble = clamp(m.bubble + 0.05, 0.0, 1.0);
      break;
    case 39:
      break;
    case 40:
      break;
    default:
      break;
  }
  g.pending_event = -1;
}

void consider_events(Game& g) {
  if (g.week < 4 || g.pending_event >= 0) return;
  const Macro& m = g.countries[g.player];
  const Profile& p = kProfiles[g.player];
  const double risk = risk_premium(g, static_cast<int>(g.player));
  const bool election_year = (g.week / 52) % 4 == 3;
  const bool checks[kEvents] = {
      m.bank < 0.5,
      m.fx_yoy < -20.0 || (risk > 1.6 && m.reserves < 6.0),
      m.pi > 22.0,
      m.bank < 0.62 && g.crises >= 1,
      g.pressure >= 80.0 && !has_focus(g, 0),
      m.pi > p.pi_star + 6.0,
      m.debt > 105.0 && risk > 1.0,
      g.week % 208 == 170,
      sick_neighbour(g) >= 0,
      true, true, true, true, true,
      true,
      m.bubble > 0.6,
      m.pi < 0.3,
      g.pressure > 55.0 || election_year,
      true, true,
      m.fx > 112.0,
      m.bubble > 0.4,
      static_cast<int>(g.player) != Dawei,
      m.bubble > 0.3,
      true,
      true, true, true, true,
      m.pi > 5.0 && static_cast<int>(g.player) == Ramona,
      true,
      m.pi > p.pi_star + 1.0,
      true, true, true, true, true, true, true, true, true,
  };
  constexpr double chances[] = {
      1, 0.3, 0.4, 0.1, 0.25, 0.2, 0.12, 1, 0.4,
      0.0003, 0.0003, 0.0003, 0.0003, 0.0003,
      0.004, 0.05, 0.1, 0.008, 0.003, 0.004,
      0.08, 0.006, 0.0015, 0.004, 0.0015,
      0.004, 0.004, 0.004, 0.005, 0.006, 0.004,
      0.006, 0.004, 0.003, 0.003, 0.004, 0.003, 0.002, 0.003, 0.002, 0.003,
  };
  constexpr int cooldowns[] = {
      20, 26, 52, 156, 20, 104, 78, 100, 40,
      9999, 9999, 9999, 9999, 9999,
      104, 52, 52, 104, 156, 104,
      156, 156, 400, 208, 400,
      156, 208, 156, 104, 156, 208,
      78, 104, 156, 208, 78, 208, 208, 208, 208, 156,
  };
  constexpr int only[] = {
      -1, -1, -1, -1, -1, -1, -1, -1, -1,
      -1, -1, -1, -1, -1,
      -1, -1, -1, -1, -1, -1,
      -1, -1, -1, -1, -1,
      Lion, Dawei, Nordlan, Serein, Ramona, Velden,
      -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
  };
  static_assert(sizeof(chances) / sizeof(chances[0]) == kEvents);
  static_assert(sizeof(cooldowns) / sizeof(cooldowns[0]) == kEvents);
  static_assert(sizeof(only) / sizeof(only[0]) == kEvents);
  for (int i = 0; i < kEvents; ++i) {
    if (only[i] >= 0 && only[i] != static_cast<int>(g.player)) continue;
    double chance = chances[i];
    if (i == 0) {
      if (has_focus(g, 5)) chance *= 0.5;
      if (has_focus(g, 13)) chance *= 0.5;
    }
    if (!roll(g, i, checks[i], chance, cooldowns[i])) continue;
    on_fire(g);
    return;
  }
}

bool step_week(Game& g) {
  if (g.pending_event >= 0) return false;
  g.week += 1;
  for (int id = 0; id < kCountries; ++id) step_country(g, id, world_of(g, id));
  for (int id = 0; id < kCountries; ++id) {
    if (id != static_cast<int>(g.player)) ai_policy(g, id);
  }
  politics(g);
  Macro& m = g.countries[g.player];
  const Profile& p = kProfiles[g.player];
  g.rate_log.push_back(m.rate);
  if (g.rate_log.size() > 60) g.rate_log.erase(g.rate_log.begin());
  g.loss += std::pow(m.pi - p.pi_star, 2.0) + 0.5 * std::pow(m.u - p.u_star, 2.0);
  if (m.bubble > 0.55 && m.stance > 0.3 && next_random(g) < 0.015) burst(g, static_cast<int>(g.player));
  consider_events(g);
  return true;
}

}  // namespace

int ls_sandbox_preview_focus(int player, uint32_t seed, int weeks, int focus, LsWeekSnap* out) {
  if (player < 0 || player >= kCountries || weeks < 1 || weeks > 520 || focus < -1 || focus >= 16 || out == nullptr) {
    return -1;
  }
  Game g = create_game(static_cast<Country>(player), seed);
  int last_event = -1;
  for (int i = 0; i < weeks; ++i) {
    if (focus >= 0) try_buy_focus(g, focus);
    if (!step_week(g)) return -1;
    last_event = g.pending_event;
    if (g.pending_event >= 0) resolve_passive(g);
  }
  const Macro& m = g.countries[player];
  out->week = g.week;
  out->rng = g.rng;
  out->rate = m.rate;
  out->pi = m.pi;
  out->fx = m.fx;
  out->u = m.u;
  out->gap = m.gap;
  out->trust = m.trust;
  out->loss = g.loss;
  out->points = g.points;
  out->approval = g.approval;
  out->event_index = last_event;
  out->bank = m.bank;
  out->reserves = m.reserves;
  return 0;
}

int ls_sandbox_preview(int player, uint32_t seed, int weeks, LsWeekSnap* out) {
  return ls_sandbox_preview_focus(player, seed, weeks, -1, out);
}
