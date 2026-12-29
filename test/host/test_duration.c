/* Standalone header consumer. No Chrono object file, counter or Init. */
#include "chrono.h"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>

typedef chrono_res_t (*convert_t)(uint64_t, eChronoRounding, tick_t *);
static const convert_t toTicks[] = {
  fChrono_NsToTicks, fChrono_UsToTicks, fChrono_MsToTicks, fChrono_SToTicks
};
static double (*const fromTicks[])(tick_t) = {
  fChrono_TicksToNs, fChrono_TicksToUs, fChrono_TicksToMs, fChrono_TicksToS
};

static void checkPair(tick_t t, tick_t d, tick_t sum, tick_t difference) {
  assert(fChrono_AddTicks(t, d) == sum);
  assert(fChrono_SubtractTicks(t, d) == difference);
  assert(fChrono_SubtractTicks(sum, d) == t);
  assert(fChrono_AddTicks(difference, d) == t);
  assert(fChrono_TimeSpanTick(t, sum) == d);
}

int main(void) {
  const uint64_t top = CHRONO_TICK_TOP_VALUE;
  tick_t out = 1U;
  for(unsigned u = 0; u < 4; ++u) {
    if(!top || !CHRONO_TICK_TO_NANOSECOND_COEF) {
      assert(toTicks[u](0, CHRONO_ROUND_UP, &out) ==
          (!top ? CHRONO_ERROR_TICK_TOP_ZERO : CHRONO_ERROR_TICK_TO_NS_ZERO));
    } else {
      assert(toTicks[u](1, CHRONO_ROUND_UP, NULL) == CHRONO_ERROR_TICK_PTR_ERROR);
      assert(toTicks[u](0, (eChronoRounding)3, &out) == CHRONO_ERROR_INVALID_ROUNDING);
    }
    assert(out == 1U);
  }
  if(!top || !CHRONO_TICK_TO_NANOSECOND_COEF) {
    return 0;
  }
  tick_t a = 0, b = 1;
  assert(fChrono_AddTicks(a++, b--) == 1U && a == 1U && b == 0U);
  assert(fChrono_SubtractTicks(a--, b++) == 1U && a == 0U && b == 1U);
  if(top <= 255U) {
    const unsigned period = (unsigned)top + 1U;
    for(unsigned t = 0; t < period; ++t) {
      for(unsigned d = 0; d < period; ++d) {
        checkPair(t, d, (t + d) % period, (t + period - d) % period);
      }
    }
  }
  /* Vectors supplied by the independent Python integer and rational oracle. */
  unsigned kind, unit, mode, valid;
  uint64_t x, y, sum, diff;
  double lower, upper;
  while(scanf("%u", &kind) == 1) {
    if(kind == 0) {
      assert(scanf("%u %" SCNu64 " %u %u %" SCNu64, &unit, &x, &mode, &valid, &y) == 5);
      out = 1U;
      assert(toTicks[unit](x, (eChronoRounding)mode, &out) ==
          (valid ? CHRONO_OK : CHRONO_ERROR_TIME_OUT_OF_RANGE));
      assert(out == (valid ? y : 1U));
    } else if(kind == 1) {
      assert(scanf("%u %" SCNu64 " %lf %lf", &unit, &x, &lower, &upper) == 4);
      const double value = fromTicks[unit]((tick_t)x);
      assert(value >= lower && value <= upper);
    } else if(kind == 2) {
      assert(scanf("%" SCNu64 " %" SCNu64 " %" SCNu64 " %" SCNu64, &x, &y, &sum, &diff) == 4);
      checkPair(x, y, sum, diff);
    } else {
      return kind == 3 ? 0 : 1;
    }
  }
  return 1;
}
