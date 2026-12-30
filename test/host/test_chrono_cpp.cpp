/* C++ consumer for both the C ABI and native C++ builds. See LICENSE. */
#include "chrono.h"
#include "hr/chrono_hr.h"
#include "long/chrono_long.h"
#include "fn/chrono_fn.h"
#include <cassert>

static unsigned commandCount;
static volatile tick_t counter = 10U;

void TestRegister(const char *, TestCommand) { ++commandCount; }
void TestParam(int, const char *, unsigned long *) {}
void TestLoop(unsigned) {}
void TestPrint(const char *, ...) {}
void fFaraabin_FlushBuffer() {}

#if CHRONO_TICK_TYPE == TICK_TYPE_FUNCTION
extern "C" tick_t readTick(void) { return counter; }
#define SOURCE readTick
#else
#define SOURCE (&counter)
#endif

int main() {
  assert(fChrono_UsToTicksDouble(1.25) == 1U);
  const tick_t ticks = fChrono_NsToTicks(2500U);
  assert(ticks == 2U && fChrono_TicksToUs(ticks) == 2.0);
  assert(fChrono_AddTicks(CHRONO_TICK_TOP_VALUE, ticks) == 1U);
  assert(fChrono_SubtractTicks(1U, ticks) == CHRONO_TICK_TOP_VALUE);
  assert(fChrono_TimeSpanTick(CHRONO_TICK_TOP_VALUE, 0U) == 1U);
  assert(fChrono_Init(SOURCE) == CHRONO_OK);
  assert(fChrono_UsToTicksDouble(1.25) == 1U);
  assert(counter == 10U);
  assert(fChronoHr_Init(SOURCE) == CHRONO_HR_OK);
  sChronoLong timer = {};
  fChronoLong_Start(&timer);
  tic_(base);
  ticHr_(high);
  counter = 2010U;
  assert(tick_() == counter && tickHr_() == counter);
  assert(tocUs_(base) == 2000U);
  assert(tocNs_(high) == 2000U);
  assert(fChronoLong_ElapsedMs(&timer) == 2U);
  ChronoFn();
  assert(commandCount == 4U);
  return 0;
}
