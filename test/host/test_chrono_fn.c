/** Host-only tests for ChronoFn with a simulated Faraabin command transport. */
#include "chrono.h"
#include "chrono_fn.h"
#include "unity_fixture.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static struct {
  const char *name;
  TestCommand run;
} Commands[4];
static unsigned Count;
static unsigned Period;
static unsigned Flushes;
static unsigned Reads;
static unsigned ReadsAtFlush[2];
static unsigned long Argument;
static tick_t Step;
static tick_t Phase;
static char Output[80];

void TestRegister(const char *name, TestCommand command) {
  TEST_ASSERT_TRUE(Count < 4U);
  Commands[Count].name = name;
  Commands[Count].run = command;
  Count++;
}

void TestParam(int count, const char *format, unsigned long *value) {
  TEST_ASSERT_EQUAL_INT(1, count);
  TEST_ASSERT_EQUAL_STRING("%lu", format);
  *value = Argument;
}

void TestLoop(unsigned periodMs) {
  Period = periodMs;
}

void TestPrint(const char *format, ...) {
  size_t used = strlen(Output);
  va_list args;
  va_start(args, format);
  int written = vsnprintf(Output + used, sizeof(Output) - used, format, args);
  va_end(args);
  TEST_ASSERT_TRUE((written >= 0) && ((size_t)written < sizeof(Output) - used));
}

void fFaraabin_FlushBuffer(void) {
  TEST_ASSERT_TRUE(Flushes < 2U);
  ReadsAtFlush[Flushes++] = Reads;
}

static tick_t fSample(void) {
  tick_t tick = Phase;
  Phase += Step;
  Reads++;
#if (CHRONO_TICK_COUNTERMODE == TICK_COUNTERMODE_DOWN)
  return CHRONO_TICK_TOP_VALUE - tick;
#else
  return tick;
#endif
}

static void fInvoke(const char *name) {
  for (unsigned i = 0U; i < Count; ++i) {
    if (strcmp(Commands[i].name, name) == 0) {
      Commands[i].run();
      return;
    }
  }
  TEST_FAIL_MESSAGE("Command not registered");
}

TEST_GROUP(ChronoFn);
TEST_SETUP(ChronoFn) {
  Count = 0U;
  Period = 0U;
  Flushes = 0U;
  Output[0] = 0;
  Phase = 42U;
  Step = 0U;
  TEST_ASSERT_EQUAL_UINT8(CHRONO_OK, fChrono_Init(fSample));
  Reads = 0U;
  ChronoFn();
  TEST_ASSERT_EQUAL_UINT32(4U, Count);
}
TEST_TEAR_DOWN(ChronoFn) {
  (void)fChrono_Init(NULL);
}

TEST(ChronoFn, TickPrintsNormalizedValue) {
  fInvoke("Tick");
  TEST_ASSERT_EQUAL_UINT32(500U, Period);
  TEST_ASSERT_EQUAL_STRING("\nTick =         42", Output);
}

static void fCheckDelay(const char *name, unsigned long argument, tick_t step) {
  Argument = argument;
  Step = step;
  Phase = CHRONO_TICK_TOP_VALUE - 1U;
  fInvoke(name);
  TEST_ASSERT_EQUAL_STRING("\nDelay Start...End", Output);
  TEST_ASSERT_EQUAL_UINT32(2U, Flushes);
  TEST_ASSERT_EQUAL_UINT32(0U, ReadsAtFlush[0]);
  TEST_ASSERT_EQUAL_UINT32(argument + 1U, ReadsAtFlush[1]);
}

TEST(ChronoFn, DelayUsUsesMicroseconds) {
  fCheckDelay("DelayUs", 3U, 1000U / CHRONO_TICK_TO_NANOSECOND_COEF);
}
TEST(ChronoFn, DelayMsUsesMilliseconds) {
  fCheckDelay("DelayMs", 5U, 1000000U / CHRONO_TICK_TO_NANOSECOND_COEF);
}
TEST(ChronoFn, DelaySUsesSeconds) {
  fCheckDelay("DelayS", 7U, 1000000000U / CHRONO_TICK_TO_NANOSECOND_COEF);
}

TEST_GROUP_RUNNER(ChronoFn) {
  RUN_TEST_CASE(ChronoFn, TickPrintsNormalizedValue);
  RUN_TEST_CASE(ChronoFn, DelayUsUsesMicroseconds);
  RUN_TEST_CASE(ChronoFn, DelayMsUsesMilliseconds);
  RUN_TEST_CASE(ChronoFn, DelaySUsesSeconds);
}

static void fRunTests(void) {
  RUN_TEST_GROUP(ChronoFn);
}

int main(int argc, char *argv[]) {
  return UnityMain(argc, (const char **)argv, fRunTests);
}
