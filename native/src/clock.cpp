#include "leostreet/engine.h"

double ls_sandbox_frame_ms(double elapsed_ms, double per_week_ms, int hidden) {
  if (hidden || !(per_week_ms > 0.0) || !(elapsed_ms > 0.0)) return 0.0;
  if (elapsed_ms > per_week_ms * 2.0) return 0.0;
  return elapsed_ms;
}

double ls_resume_catchup_seconds(double saved_at_ms, double now_ms, int paused) {
  if (paused) return 0.0;
  const double gap = (now_ms - saved_at_ms) / 1000.0;
  if (!(gap > 0.0)) return 0.0;
  const double cap = 15.0 * 60.0;
  return gap < cap ? gap : cap;
}

int ls_fx_sell(double* fx) {
  if (*fx <= 20.0) return -1;
  const double next = *fx - 1.6;
  *fx = next < 20.0 ? 20.0 : (next > 250.0 ? 250.0 : next);
  return 0;
}
