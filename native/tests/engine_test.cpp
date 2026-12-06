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
  expect(ls_sandbox_preview(1, 1, 4, &snap) == -1, "week four needs the event catalogue");
}

}  // namespace

int main() {
  test_rng();
  test_clock_and_fx();
  test_three_weeks();
  if (failures != 0) {
    std::cerr << failures << " checks failed\n";
    return 1;
  }
  std::cout << "leostreet engine checks passed\n";
  return 0;
}
