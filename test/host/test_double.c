/* Standalone binary64 consumer. Pass input bits to avoid CRT decimal parsing. */
#include "chrono.h"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

typedef tick_t (*convert_t)(double);
static const convert_t convert[] = {
  fChrono_NsToTicksDouble, fChrono_UsToTicksDouble, fChrono_MsToTicksDouble, fChrono_SToTicksDouble
};

int main(void) {
  if(!CHRONO_TICK_TOP_VALUE || !CHRONO_TICK_TO_NANOSECOND_COEF) {
    for(unsigned u = 0; u < 4; ++u) {
      assert(convert[u](1000.) == 0U);
    }
  }
  unsigned unit;
  uint64_t bits, base, original;
  while(scanf("%u %" SCNu64 " %" SCNu64 " %" SCNu64,
              &unit, &bits, &base, &original) == 4) {
    if(unit == 4U) return 0;
    double x;
    memcpy(&x, &bits, sizeof(x));
    if(unit == 5U) {
      unit = 1U;
      assert(x == fChrono_TicksToUs((tick_t)original));
    }
    const tick_t out = convert[unit](x);
    if(out != base) {
      fprintf(stderr, "unit=%u x=%.17g got=%" PRIu64 " expected=%" PRIu64 "\n",
              unit, x, (uint64_t)out, base);
      return 1;
    }
  }
  return 1;
}
