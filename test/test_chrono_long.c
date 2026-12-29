/** @file test_chrono_long.c
 *  @brief Exercise ChronoLong through the real Chrono continuous maker. See LICENSE.
 */
#include "test_chrono_long.h"
#include "chrono_long.h"
#include "unity_fixture.h"

#define PERIOD_ ((uint64_t)CHRONO_TICK_TOP_VALUE + 1U)
#define TICKS_PER_MS_ (1000000U / CHRONO_TICK_TO_NANOSECOND_COEF)

#if (TICKS_PER_MS_ == 0U) || ((1000000U % CHRONO_TICK_TO_NANOSECOND_COEF) != 0U)
#error "ChronoLong tests require an integral, nonzero number of ticks per millisecond"
#endif

static volatile tick_t TickValue;
static uint64_t Now;
static sChronoLong Timer;

#if (CHRONO_TICK_TYPE == TICK_TYPE_FUNCTION)
static tick_t fReadTick(void) {
  return TickValue;
}
#endif

static void fSetTick(uint64_t absoluteTick) {
  tick_t phase = (tick_t)(absoluteTick % PERIOD_);
#if (CHRONO_TICK_COUNTERMODE == TICK_COUNTERMODE_DOWN)
  TickValue = CHRONO_TICK_TOP_VALUE - phase;
#else
  TickValue = phase;
#endif
}

/* Never let the maker go a complete period without sampling. */
static void fAdvance(uint64_t ticks) {
  while (ticks > 0U) {
    uint64_t step = (ticks < PERIOD_) ? ticks : PERIOD_ - 1U;
    Now += step;
    ticks -= step;
    fSetTick(Now);
    fChrono_ContinuousMaker_Run();
  }
}

TEST_GROUP(ChronoLong);
TEST_SETUP(ChronoLong) {
  sChronoLong empty = {0};
  Timer = empty;
  Now = 0U;
  fSetTick(Now);
#if (CHRONO_TICK_TYPE == TICK_TYPE_FUNCTION)
  TEST_ASSERT_EQUAL_UINT8(CHRONO_OK, fChrono_Init(fReadTick));
#else
  TEST_ASSERT_EQUAL_UINT8(CHRONO_OK, fChrono_Init(&TickValue));
#endif
}

TEST_TEAR_DOWN(ChronoLong) {
  (void)fChrono_Init(NULL);
}

TEST(ChronoLong, StoppedAndRestartedTimer) {
  fChronoLong_StartTimeoutMs(&Timer, 100U);
  fAdvance(23ULL * TICKS_PER_MS_);
  TEST_ASSERT_EQUAL_UINT64(23U, fChronoLong_ElapsedMs(&Timer));
  fChronoLong_Stop(&Timer);
  fAdvance(2000ULL * TICKS_PER_MS_);
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoLong_ElapsedMs(&Timer));
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoLong_ElapsedS(&Timer));
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoLong_LeftMs(&Timer));
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoLong_LeftS(&Timer));
  TEST_ASSERT_FALSE(fChronoLong_IsTimeout(&Timer));
  fChronoLong_Start(&Timer);
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoLong_ElapsedMs(&Timer));
}

TEST(ChronoLong, PendingWrapAndRecordedWrapAgree) {
  fAdvance(PERIOD_ - 1U);
  fChronoLong_Start(&Timer);
  fSetTick(PERIOD_);
  uint64_t expected = PERIOD_ / TICKS_PER_MS_ - Now / TICKS_PER_MS_;
  TEST_ASSERT_EQUAL_UINT64(expected, fChronoLong_ElapsedMs(&Timer));
  fAdvance(1U);
  TEST_ASSERT_EQUAL_UINT64(expected, fChronoLong_ElapsedMs(&Timer));
  fAdvance(3U * PERIOD_ + 19U);
  expected = Now / TICKS_PER_MS_ - (PERIOD_ - 1U) / TICKS_PER_MS_;
  TEST_ASSERT_EQUAL_UINT64(expected, fChronoLong_ElapsedMs(&Timer));
  TEST_ASSERT_EQUAL_UINT64(expected / 1000U, fChronoLong_ElapsedS(&Timer));
}

TEST(ChronoLong, MillisecondWrapIncludesZero) {
  fChronoLong_StartTimeoutMs(&Timer, 2U);
  Timer._startTimeMs = UINT64_MAX;
  TEST_ASSERT_EQUAL_UINT64(1U, fChronoLong_ElapsedMs(&Timer));
  TEST_ASSERT_EQUAL_UINT64(1U, fChronoLong_LeftMs(&Timer));
  TEST_ASSERT_FALSE(fChronoLong_IsTimeout(&Timer));
  fAdvance(TICKS_PER_MS_);
  TEST_ASSERT_TRUE(fChronoLong_IsTimeout(&Timer));
}

TEST(ChronoLong, TimeoutMsExpiresAtDeadline) {
  fChronoLong_StartTimeoutMs(&Timer, 1500U);
  fAdvance(1500ULL * TICKS_PER_MS_ - 1U);
  TEST_ASSERT_EQUAL_UINT64(1U, fChronoLong_LeftMs(&Timer));
  TEST_ASSERT_FALSE(fChronoLong_IsTimeout(&Timer));
  fAdvance(1U);
  TEST_ASSERT_TRUE(fChronoLong_IsTimeout(&Timer));
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoLong_LeftMs(&Timer));
  fAdvance(TICKS_PER_MS_);
  TEST_ASSERT_TRUE(fChronoLong_IsTimeout(&Timer));
  fChronoLong_StartTimeoutMs(&Timer, 1U);
  TEST_ASSERT_FALSE(fChronoLong_IsTimeout(&Timer));
}

TEST(ChronoLong, ZeroWholeSecondsLeftDoesNotExpireEarly) {
  fChronoLong_StartTimeoutS(&Timer, 2U);
  fAdvance(1000ULL * TICKS_PER_MS_);
  TEST_ASSERT_EQUAL_UINT64(1U, fChronoLong_LeftS(&Timer));
  fAdvance(999ULL * TICKS_PER_MS_);
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoLong_LeftS(&Timer));
  TEST_ASSERT_EQUAL_UINT64(1U, fChronoLong_LeftMs(&Timer));
  TEST_ASSERT_FALSE(fChronoLong_IsTimeout(&Timer));
  fAdvance(TICKS_PER_MS_);
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoLong_LeftS(&Timer));
  TEST_ASSERT_TRUE(fChronoLong_IsTimeout(&Timer));
}

TEST(ChronoLong, ZeroTimeoutAndLatePoll) {
  fChronoLong_StartTimeoutS(&Timer, 0U);
  TEST_ASSERT_TRUE(fChronoLong_IsTimeout(&Timer));
  fChronoLong_StartTimeoutMs(&Timer, 7U);
  fAdvance(30ULL * TICKS_PER_MS_);
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoLong_LeftMs(&Timer));
  TEST_ASSERT_TRUE(fChronoLong_IsTimeout(&Timer));
}

TEST(ChronoLong, LargeDurationsUse64BitArithmeticAndSaturate) {
  const uint64_t limit = UINT64_MAX / 1000U;
  fChronoLong_StartTimeoutS(&Timer, limit);
  TEST_ASSERT_EQUAL_UINT64(limit * 1000U, fChronoLong_LeftMs(&Timer));
  fChronoLong_StartTimeoutS(&Timer, limit + 1U);
  TEST_ASSERT_EQUAL_UINT64(UINT64_MAX, fChronoLong_LeftMs(&Timer));
  fChronoLong_StartTimeoutMs(&Timer, UINT64_MAX);
  fAdvance(TICKS_PER_MS_);
  TEST_ASSERT_EQUAL_UINT64(UINT64_MAX - 1U, fChronoLong_LeftMs(&Timer));
}

TEST(ChronoLong, IndependentTimersAcross32BitMilliseconds) {
  sChronoLong second = {0};
  uint64_t duration = (uint64_t)UINT32_MAX + 3U;
  fChronoLong_StartTimeoutMs(&Timer, duration);
  fAdvance((duration - 1U) * TICKS_PER_MS_);
  fChronoLong_Start(&second);
  TEST_ASSERT_EQUAL_UINT64(duration - 1U, fChronoLong_ElapsedMs(&Timer));
  TEST_ASSERT_EQUAL_UINT64(1U, fChronoLong_LeftMs(&Timer));
  fAdvance(TICKS_PER_MS_);
  TEST_ASSERT_TRUE(fChronoLong_IsTimeout(&Timer));
  TEST_ASSERT_EQUAL_UINT64(1U, fChronoLong_ElapsedMs(&second));
}

TEST_GROUP_RUNNER(ChronoLong) {
  RUN_TEST_CASE(ChronoLong, StoppedAndRestartedTimer);
  RUN_TEST_CASE(ChronoLong, PendingWrapAndRecordedWrapAgree);
  RUN_TEST_CASE(ChronoLong, MillisecondWrapIncludesZero);
  RUN_TEST_CASE(ChronoLong, TimeoutMsExpiresAtDeadline);
  RUN_TEST_CASE(ChronoLong, ZeroWholeSecondsLeftDoesNotExpireEarly);
  RUN_TEST_CASE(ChronoLong, ZeroTimeoutAndLatePoll);
  RUN_TEST_CASE(ChronoLong, LargeDurationsUse64BitArithmeticAndSaturate);
  if (PERIOD_ >= 4294967296ULL) {
    RUN_TEST_CASE(ChronoLong, IndependentTimersAcross32BitMilliseconds);
  }
}

static void fRunTests(void) {
  RUN_TEST_GROUP(ChronoLong);
}

int fTestChronoLong_Run(int argc, const char *argv[]) {
  return UnityMain(argc, argv, fRunTests);
}
