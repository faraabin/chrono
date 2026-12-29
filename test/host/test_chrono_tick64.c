/* Exercise the full 64-bit period and invalid time conversions. See LICENSE. */
#include "chrono.h"
#include <assert.h>
#include <math.h>

int main(void) {
  volatile tick_t counter = 0;
#if CHRONO_TICK_TO_NANOSECOND_COEF == 0U
  assert(fChrono_Init(&counter) == CHRONO_ERROR_TICK_TO_NS_ZERO);
#else
  tick_t raw = 0;
  assert(fChrono_TimeSpanTick(UINT64_MAX, 0U) == 1U);
  assert(fChrono_Init(&counter) == CHRONO_OK);
  assert(fChrono_SetTimeS(1.25, &raw) == CHRONO_OK);
  counter = raw;
  assert(fChrono_GetContinuousTick() == 1250000U);
  assert(fChrono_SetTimeS(1.0e20, &raw) == CHRONO_ERROR_TIME_OUT_OF_RANGE);
  assert(fChrono_SetTimeS(NAN, &raw) == CHRONO_ERROR_TIME_OUT_OF_RANGE);
  assert(raw == counter);
  assert(fChrono_GetContinuousTick() == 1250000U);
#endif
  return 0;
}
