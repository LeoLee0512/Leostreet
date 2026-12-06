#include "leostreet/engine.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>

namespace {

int failures = 0;

void expect(bool ok, const char* message) {
  if (ok) return;
  std::cerr << message << '\n';
  ++failures;
}

void expect_near(double got, double want, const char* message) {
  if (std::abs(got - want) <= 1e-9) return;
  std::cerr << message << " got " << got << " want " << want << '\n';
  ++failures;
}

void test_rng() {
  const double want[] = {0.6270739405881613, 0.002735721180215478, 0.5274470399599522,
                         0.9810509674716741, 0.9683778982143849, 0.281103502959013,
                         0.6128388606011868, 0.7207431411370635};
  uint32_t state = 1;
  for (double value : want) expect_near(ls_rng_next(&state), value, "rng sequence");

  uint32_t draw_state = 1;
  const double draw_values[] = {0.6270739405881613, 0.9079747842624784, 0.459205248625949,
                                0.7484363107942045};
  const uint32_t draw_next[] = {1015568748u, 1586005467u, 2165703038u, 3027450565u};
  for (int i = 0; i < 4; ++i) {
    double value = 0;
    uint32_t next = 0;
    ls_story_draw(draw_state, 1, &value, &next);
    expect_near(value, draw_values[i], "story draw");
    expect(next == draw_next[i], "story draw state");
    draw_state = next;
  }
}

void test_clock_and_fx() {
  expect_near(ls_sandbox_frame_ms(40, 1000, 0), 40, "short frame");
  expect_near(ls_sandbox_frame_ms(10000, 1000, 0), 0, "stalled frame");
  expect_near(ls_sandbox_frame_ms(10000, 1000, 1), 0, "hidden frame");
  expect_near(ls_resume_catchup_seconds(1000, 6000, 0), 5, "short resume");
  expect_near(ls_resume_catchup_seconds(1000, 6000, 1), 0, "paused resume");
  expect_near(ls_resume_catchup_seconds(1000, 1000 + 60 * 60000.0, 0), 15 * 60, "capped resume");

  double fx = 30;
  const double want[] = {28.4, 26.8, 25.2, 23.6, 22.0, 20.4, 20.0};
  for (double value : want) {
    expect(ls_fx_sell(&fx) == 0, "sell should move");
    expect_near(fx, value, "fx band");
  }
  expect(ls_fx_sell(&fx) == -1, "floor refuses another sale");
}

void test_three_weeks() {
  LsWeekSnap snap{};
  expect(ls_sandbox_preview(1, 1, 3, &snap) == 0, "preview runs");
  expect(snap.week == 3, "week");
  expect(snap.rng == 1752472017u, "rng after three weeks");
  expect_near(snap.rate, 2.5, "rate");
  expect_near(snap.pi, 3.400765876484547, "inflation");
  expect_near(snap.fx, 98.91492314863834, "fx");
  expect_near(snap.u, 4.3910191942751755, "unemployment");
  expect_near(snap.gap, 1.483810446962232, "gap");
  expect_near(snap.trust, 60.765382581631464, "trust");
  expect_near(snap.loss, 6.377884625944159, "loss");
  expect_near(snap.points, 43.2523058897302, "points");
  expect_near(snap.approval, 60.59373553101552, "approval");
  LsWeekSnap later{};
  expect(ls_sandbox_preview(1, 1, 16, &later) == 0, "sixteen weeks");
  expect(later.week == 16, "week 16");
  expect(later.rng == 70602792u, "rng at week 16");
  expect_near(later.pi, 3.481053618201803, "inflation at week 16");
  expect_near(later.fx, 94.88756040047642, "fx at week 16");
  expect_near(later.loss, 36.457262941562675, "loss at week 16");

  LsWeekSnap year{};
  expect(ls_sandbox_preview(1, 1, 80, &year) == 0, "eighty weeks");
  expect(year.rng == 2857627736u, "rng at week 80");
  expect_near(year.pi, 4.320793737535935, "inflation at week 80");
  expect_near(year.fx, 82.08637218028942, "fx at week 80");
  expect_near(year.loss, 296.43715586194804, "loss at week 80");

  LsWeekSnap insured{};
  expect(ls_sandbox_preview_focus(1, 1, 80, 5, &insured) == 0, "deposit insurance");
  expect_near(insured.points, 70.91888263044781, "points after deposit insurance");
  expect_near(insured.bank, 0.7344659531302978, "banks after deposit insurance");
  expect_near(insured.pi, 4.320793737535935, "inflation unchanged by deposit insurance");

  LsWeekSnap reserves{};
  expect(ls_sandbox_preview_focus(1, 1, 80, 9, &reserves) == 0, "reserve build");
  expect_near(reserves.points, 80.91888263044781, "points after reserve build");
  expect_near(reserves.reserves, 10.754470441862834, "reserves after reserve build");

  LsWeekSnap floated{};
  expect(ls_sandbox_preview_focus(1, 1, 80, 10, &floated) == 0, "free float");
  expect(floated.rng == 2857627736u, "rng after free float");
  expect_near(floated.pi, 3.683505299034424, "inflation after free float");
  expect_near(floated.fx, 85.7621161116271, "fx after free float");
  expect_near(floated.trust, 72.06094637707805, "trust after free float");
  expect_near(floated.loss, 234.87683703722314, "loss after free float");
  expect_near(floated.points, 71.05053258145473, "points after free float");
  expect_near(floated.approval, 63.781547928348736, "approval after free float");

  LsWeekSnap independent{};
  expect(ls_sandbox_preview_focus(1, 1, 80, 0, &independent) == 0, "independence");
  expect_near(independent.pi, 4.314170199647299, "inflation after independence");
  expect_near(independent.fx, 82.1707025456507, "fx after independence");
  expect_near(independent.trust, 73.57726780840864, "trust after independence");
  expect_near(independent.loss, 296.23214992464034, "loss after independence");
  expect_near(independent.points, 51.183054406706376, "points after independence");
  expect_near(independent.approval, 61.06813852982992, "approval after independence");

  LsWeekSnap locked{};
  expect(ls_sandbox_preview_focus(1, 1, 80, 3, &locked) == 0, "guidance stays locked");
  expect_near(locked.points, 130.91888263044783, "points when the focus cannot start");
  expect_near(locked.pi, year.pi, "locked focus leaves the economy alone");
}

void test_story_step() {
  LsStoryRules rules{};
  rules.start_rate = 0.06;
  rules.max_rate = 0.3;
  rules.peg_rate = 1;
  rules.band = 0.05;
  rules.reserve_efficiency = 1.5;
  rules.rate_defence_cap = 0.55;
  rules.rate_drag_k = 0.12;
  rules.reserve_pot = 26000;
  rules.allow_halt = 1;
  rules.allow_pledge = 1;
  rules.ends_on_break = 1;
  rules.equity_floor = 58;
  rules.contain_target = 0.55;
  LsStoryState run{};
  run.day = 1;
  run.days = 8;
  run.equity = 100;
  run.reserves = 26000;
  run.rate = 0.06;
  run.rate_high = 0.06;
  run.spot = 1;
  run.book = 100;
  run.credibility = 1;
  run.drift = 0.13333333333333333;
  run.wave_scale = 0.9470899865848017;
  run.shock_scale = 0.9210578692185503;
  run.esc_norm = 0.6796526001545533;
  run.escalation = 1.7;
  run.tempo = 1;
  LsStoryOrders orders{};
  uint32_t rng = 1;
  const int has_phase[] = {1, 0, 1, 1, 0};
  const double pressure[] = {0.16650618575811385, 0, 0.28245925478041173, 0.3679618967771531, 0};
  const double shock[] = {0.04162654643952846, 0, 0.060526983167231076, 0.11498809274286033, 0};
  const double want_pressure[] = {0.1135324253852734, 0.23139878638580214, 0.45282193598847587,
                                  0.8058907233803845, 0.951204581381018};
  const double want_equity[] = {96.41035791831807, 97.19701781776595, 91.70351391151792, 82.39852317530949,
                                82.12726335319489};
  const double want_book[] = {97.12828633465446, 97.7623006012651, 93.34193798278419, 85.76494703722385,
                              85.53907323870939};
  const uint32_t want_rng[] = {1015568748u, 1586005467u, 2165703038u, 3027450565u, 217083232u};
  for (int i = 0; i < 5; ++i) {
    ls_story_step(&run, &rules, &orders, has_phase[i], pressure[i], shock[i], &rng);
    expect_near(run.pressure, want_pressure[i], "story pressure");
    expect_near(run.equity, want_equity[i], "story equity");
    expect_near(run.book, want_book[i], "story book");
    expect(rng == want_rng[i], "story rng");
  }
  expect(run.day == 6, "story day");
  expect(run.peg_broken == 0, "line still held");
  expect(run.won == 0, "the week is not over");
}

void test_story_judge() {
  LsStoryState run{};
  run.equity = 70;
  run.pressure = 0.4;
  run.book = 112;
  LsStoryRules rules{};
  rules.equity_floor = 58;
  rules.contain_target = 0.55;
  rules.score_target = 0.1;
  expect(ls_story_judge(&run, &rules) == 1, "contain holds");
  run.pressure = 0.7;
  expect(ls_story_judge(&run, &rules) == 0, "contain misses");
  rules.objective = 1;
  expect(ls_story_judge(&run, &rules) == 1, "holding the line ignores pressure");
  rules.objective = 2;
  expect(ls_story_judge(&run, &rules) == 0, "the line is still there");
  run.peg_broken = 1;
  expect(ls_story_judge(&run, &rules) == 1, "breaking the line");
  rules.objective = 3;
  expect(ls_story_judge(&run, &rules) == 1, "the book is up");
  rules.score_target = 0.2;
  expect(ls_story_judge(&run, &rules) == 0, "the book is not up enough");
  rules.objective = 4;
  rules.score_target = 1.1;
  rules.defend_side = 1;
  expect(ls_story_judge(&run, &rules) == 0, "a defender who lost the line did not survive");
  rules.defend_side = 0;
  expect(ls_story_judge(&run, &rules) == 1, "a fund can survive a broken line");
  rules.objective = 5;
  rules.score_target = 70;
  expect(ls_story_judge(&run, &rules) == 1, "the index was revived");
  rules.score_target = 71;
  expect(ls_story_judge(&run, &rules) == 0, "the index is short");
}

}  // namespace

int main() {
  test_rng();
  test_clock_and_fx();
  test_three_weeks();
  test_story_step();
  test_story_judge();
  if (failures != 0) {
    std::cerr << failures << " checks failed\n";
    return 1;
  }
  std::cout << "leostreet engine checks passed\n";
  return 0;
}
