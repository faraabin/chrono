/** @file test_chrono_hr.c
 *  @brief ChronoHr unit tests with a deterministic tick source. See LICENSE.
 */
#include "test_chrono_hr.h"
#include "chrono_hr.h"
#include "unity_fixture.h"
#include <float.h>
#include <math.h>

#define HR_TOP_     CHRONO_HR_TICK_TOP_VALUE
#define HR_PERIOD_  ((uint64_t)HR_TOP_ + 1U)
#define HR_NS_      ((double)CHRONO_HR_TICK_TO_NANOSECOND_COEF)

static volatile tick_hr_t TickValue;
static sChronoHr Timer;

/* The reference timeline always counts up, regardless of hardware direction. */
static void fSetTick(uint64_t absoluteTick) {
  tick_hr_t phase = (tick_hr_t)(absoluteTick % HR_PERIOD_);
#if (CHRONO_HR_TICK_COUNTERMODE == TICK_COUNTERMODE_DOWN)
  TickValue = HR_TOP_ - phase;
#else
  TickValue = phase;
#endif
}

#if (CHRONO_HR_TICK_TYPE == TICK_TYPE_FUNCTION)
static uint32_t ReadCount;
static bool_t Advance;
static bool_t Nest;
static uint64_t NestedTick;

static tick_hr_t fReadTick(void) {
  tick_hr_t sample = TickValue;
  ReadCount++;
  if (Advance) {
#if (CHRONO_HR_TICK_COUNTERMODE == TICK_COUNTERMODE_DOWN)
    TickValue = (sample == 0U) ? HR_TOP_ : sample - 1U;
#else
    TickValue = (sample == HR_TOP_) ? 0U : sample + 1U;
#endif
  }
  if (Nest) {
    Nest = FALSE;
    fSetTick(12U);
    NestedTick = fChronoHr_GetContinuousTick();
  }
  return sample;
}
#define HR_INIT_() fChronoHr_Init(fReadTick)
#else
#define HR_INIT_() fChronoHr_Init(&TickValue)
#endif

static void fReset(uint64_t tick) {
  fSetTick(tick);
#if (CHRONO_HR_TICK_TYPE == TICK_TYPE_FUNCTION)
  ReadCount = 0U;
  Advance = FALSE;
  Nest = FALSE;
#endif
  TEST_ASSERT_EQUAL_UINT8(CHRONO_HR_OK, HR_INIT_());
}

/* Use the output precision for comparisons. NaN also fails the comparison. */
static void fCheckNs(double expected, timeNs_t actual) {
  double epsilon = (sizeof(timeNs_t) == sizeof(float)) ? FLT_EPSILON : DBL_EPSILON;
  TEST_ASSERT_TRUE_MESSAGE(fabs((double)actual - expected) <= 2.0 * epsilon * fabs(expected),
                           "Nanosecond value outside rounding tolerance");
}

TEST_GROUP(HrInit);
TEST_SETUP(HrInit) {
  fSetTick(0U);
}
TEST_TEAR_DOWN(HrInit) {
  (void)fChronoHr_Init(NULL);
}

TEST(HrInit, RejectsInvalidConfigurationOrNullSource) {
  if (HR_TOP_ == 0U) {
    TEST_ASSERT_EQUAL_UINT8(CHRONO_HR_ERROR_TICK_TOP_ZERO, HR_INIT_());
  } else if (HR_NS_ == 0.0) {
    TEST_ASSERT_EQUAL_UINT8(CHRONO_HR_ERROR_TICK_TO_NS_ZERO, HR_INIT_());
  } else {
    fReset(1U);
    TEST_ASSERT_EQUAL_UINT8(CHRONO_HR_ERROR_TICK_PTR_ERROR, fChronoHr_Init(NULL));
  }
  TEST_ASSERT_FALSE(fChronoHr_IsTickNsAvailable());
}

#ifdef CHRONO_HR_USE_FULL_ASSERT
TEST(HrInit, GuardsUninitializedCalls) {
  (void)fChronoHr_Init(NULL);
  TEST_ASSERT_TRUE(fChronoHr_GetTickPointer() == NULL);
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoHr_GetTick());
  fChronoHr_ContinuousMaker_Run();
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoHr_GetContinuousTick());
  fCheckNs(0.0, nanos_());
  fChronoHr_DelayNs(1U);
  fCheckNs(0.0, fChronoHr_GetMaxMeasurableTimeNs());
}
#endif

TEST_GROUP_RUNNER(HrInit) {
  RUN_TEST_CASE(HrInit, RejectsInvalidConfigurationOrNullSource);
#ifdef CHRONO_HR_USE_FULL_ASSERT
  RUN_TEST_CASE(HrInit, GuardsUninitializedCalls);
#endif
}

TEST_GROUP(HrTick);
TEST_SETUP(HrTick) {
  fReset(0U);
}
TEST_TEAR_DOWN(HrTick) {
  (void)fChronoHr_Init(NULL);
}

TEST(HrTick, ReportsConfigurationAndSource) {
  TEST_ASSERT_TRUE(fChronoHr_IsTickNsAvailable());
  TEST_ASSERT_TRUE(fChronoHr_GetRamUsage() >= sizeof(tick_hr_t));
  TEST_ASSERT_EQUAL_UINT64(HR_TOP_, fChronoHr_GetTickTopValue());
  TEST_ASSERT_TRUE(fChronoHr_GetTickToNsCoef() == HR_NS_);
  fCheckNs((double)HR_TOP_ * HR_NS_, fChronoHr_GetMaxMeasurableTimeNs());
#if (CHRONO_HR_TICK_TYPE == TICK_TYPE_FUNCTION)
  TEST_ASSERT_TRUE(fChronoHr_GetTickPointer() == fReadTick);
#else
  TEST_ASSERT_TRUE(fChronoHr_GetTickPointer() == &TickValue);
#endif
  fSetTick(HR_TOP_);
  TEST_ASSERT_EQUAL_UINT64(HR_TOP_, tickHr_());
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoHr_GetTickInitValue());
}

TEST(HrTick, PreservesInitialPhaseAndFirstWrap) {
  fReset(HR_TOP_);
  TEST_ASSERT_EQUAL_UINT64(HR_TOP_, fChronoHr_GetTickInitValue());
  TEST_ASSERT_EQUAL_UINT64(HR_TOP_, fChronoHr_GetContinuousTick());
  fSetTick(0U);
  TEST_ASSERT_EQUAL_UINT64(HR_PERIOD_, fChronoHr_GetContinuousTick());
  TEST_ASSERT_EQUAL_UINT64(HR_PERIOD_, fChronoHr_GetContinuousTick());
  fChronoHr_ContinuousMaker_Run();
  TEST_ASSERT_EQUAL_UINT64(HR_PERIOD_, fChronoHr_GetContinuousTick());
  fCheckNs((double)HR_PERIOD_ * HR_NS_, nanos_());
  fReset(3U);
  TEST_ASSERT_EQUAL_UINT64(3U, fChronoHr_GetContinuousTick());
}

TEST(HrTick, MatchesAbsoluteTimelineAtMaximumValidMakerGap) {
  uint64_t t = 0U;
  for (unsigned i = 0U; i < 100U; ++i) {
    t += HR_TOP_;
    fSetTick(t);
    TEST_ASSERT_EQUAL_UINT64(t, fChronoHr_GetContinuousTick());
    fChronoHr_ContinuousMaker_Run();
    TEST_ASSERT_EQUAL_UINT64(t, fChronoHr_GetContinuousTick());
    fCheckNs((double)t * HR_NS_, fChronoHr_GetContinuousTickNs());
  }
}

#if (HR_TOP_ <= 31U)
TEST(HrTick, ChecksEverySmallCounterPhaseAndGap) {
  for (uint32_t phase = 0U; phase <= HR_TOP_; ++phase) {
    for (uint32_t gap = 0U; gap <= HR_TOP_; ++gap) {
      fReset(phase);
      fSetTick(phase + gap);
      TEST_ASSERT_EQUAL_UINT64(phase + gap, fChronoHr_GetContinuousTick());
      fChronoHr_ContinuousMaker_Run();
      TEST_ASSERT_EQUAL_UINT64(phase + gap, fChronoHr_GetContinuousTick());
    }
  }
}
#endif

TEST(HrTick, PreservesIntegerTicksBeyondFloatPrecision) {
  fSetTick(16777217U);
  TEST_ASSERT_EQUAL_UINT64(16777217U, fChronoHr_GetContinuousTick());
  fCheckNs(16777217.0 * HR_NS_, nanos_());
  fSetTick(16777218U);
  TEST_ASSERT_EQUAL_UINT64(16777218U, fChronoHr_GetContinuousTick());
}

TEST(HrTick, ComputesSpansAcrossWrap) {
  TEST_ASSERT_EQUAL_UINT64(0U, fChronoHr_TimeSpanTick(3U, 3U));
  TEST_ASSERT_EQUAL_UINT64(1U, fChronoHr_TimeSpanTick(HR_TOP_, 0U));
  TEST_ASSERT_EQUAL_UINT64(HR_TOP_, fChronoHr_TimeSpanTick(1U, 0U));
  fCheckNs(4.0 * HR_NS_, fChronoHr_TimeSpanNs(HR_TOP_ - 2U, 1U));
}

#if (CHRONO_HR_TICK_TYPE == TICK_TYPE_FUNCTION)
TEST(HrTick, SamplesOncePerCall) {
  TEST_ASSERT_EQUAL_UINT32(1U, ReadCount);
  fChronoHr_ContinuousMaker_Run();
  TEST_ASSERT_EQUAL_UINT32(2U, ReadCount);
  (void)fChronoHr_GetContinuousTick();
  TEST_ASSERT_EQUAL_UINT32(3U, ReadCount);
  (void)nanos_();
  TEST_ASSERT_EQUAL_UINT32(4U, ReadCount);
}

TEST(HrTick, NestedReadersReturnTheirOwnSample) {
  fSetTick(10U);
  Nest = TRUE;
  TEST_ASSERT_EQUAL_UINT64(10U, fChronoHr_GetContinuousTick());
  TEST_ASSERT_EQUAL_UINT64(12U, NestedTick);
}

TEST(HrTick, DelayAdvancesAcrossWrap) {
  fSetTick(HR_TOP_ - 2U);
  ReadCount = 0U;
  Advance = TRUE;
  delayNanoseconds_((timeNs_t)(12.0 * HR_NS_));
  TEST_ASSERT_EQUAL_UINT32(13U, ReadCount);
}

TEST(HrTick, AveragesSimulatedTicTocCost) {
  Advance = TRUE;
  ReadCount = 0U;
  fCheckNs(HR_NS_, fChronoHr_MeasureAverageOverheadOfTicTocNs(8U));
  TEST_ASSERT_EQUAL_UINT32(16U, ReadCount);
  /* The default average adds 100 samples in double precision before division. */
  double average = fChronoHr_MeasureAverageOverheadOfTicTocNs_();
  double epsilon = (sizeof(timeNs_t) == sizeof(float)) ? FLT_EPSILON : DBL_EPSILON;
  TEST_ASSERT_TRUE(fabs(average - HR_NS_) <= HR_NS_ * (100.0 * DBL_EPSILON + 2.0 * epsilon));
  TEST_ASSERT_EQUAL_UINT32(216U, ReadCount);
}
#endif

TEST(HrTick, ZeroDelayAndStationaryClock) {
  fChronoHr_DelayNs(0U);
  fCheckNs(0.0, fChronoHr_MeasureAverageOverheadOfTicTocNs(1U));
}

TEST_GROUP_RUNNER(HrTick) {
  RUN_TEST_CASE(HrTick, ReportsConfigurationAndSource);
  RUN_TEST_CASE(HrTick, PreservesInitialPhaseAndFirstWrap);
  RUN_TEST_CASE(HrTick, MatchesAbsoluteTimelineAtMaximumValidMakerGap);
#if (HR_TOP_ <= 31U)
  RUN_TEST_CASE(HrTick, ChecksEverySmallCounterPhaseAndGap);
#endif
  if (HR_TOP_ >= 16777218U) {
    RUN_TEST_CASE(HrTick, PreservesIntegerTicksBeyondFloatPrecision);
  }
  RUN_TEST_CASE(HrTick, ComputesSpansAcrossWrap);
  RUN_TEST_CASE(HrTick, ZeroDelayAndStationaryClock);
#if (CHRONO_HR_TICK_TYPE == TICK_TYPE_FUNCTION)
  RUN_TEST_CASE(HrTick, SamplesOncePerCall);
  RUN_TEST_CASE(HrTick, NestedReadersReturnTheirOwnSample);
  RUN_TEST_CASE(HrTick, DelayAdvancesAcrossWrap);
  RUN_TEST_CASE(HrTick, AveragesSimulatedTicTocCost);
#endif
}

TEST_GROUP(HrObject);
TEST_SETUP(HrObject) {
  sChronoHr empty = {0};
  Timer = empty;
  fReset(HR_TOP_ - 2U);
}
TEST_TEAR_DOWN(HrObject) {
  (void)fChronoHr_Init(NULL);
}

#ifdef CHRONO_HR_USE_FULL_ASSERT
TEST(HrObject, RejectsNullObjects) {
  fChronoHr_Start(NULL);
  fChronoHr_Stop(NULL);
  fChronoHr_StartTimeoutNs(NULL, 1U);
  TEST_ASSERT_FALSE(fChronoHr_IsTimeout(NULL));
  fCheckNs(0.0, fChronoHr_LeftNs(NULL));
  fCheckNs(0.0, fChronoHr_ElapsedNs(NULL));
  fCheckNs(0.0, fChronoHr_IntervalNs(NULL));
}
#endif

TEST(HrObject, StopFreezesElapsedAndRestartResetsIt) {
  fChronoHr_Start(&Timer);
  fSetTick(1U);
  fCheckNs(4.0 * HR_NS_, fChronoHr_ElapsedNs(&Timer));
  fChronoHr_Stop(&Timer);
  fSetTick(3U);
  fCheckNs(4.0 * HR_NS_, fChronoHr_ElapsedNs(&Timer));
  fCheckNs(0.0, fChronoHr_IntervalNs(&Timer));
  fChronoHr_Start(&Timer);
  fCheckNs(0.0, fChronoHr_ElapsedNs(&Timer));
}

TEST(HrObject, IntervalUpdatesOnlyItsOwnStart) {
  ticHr_(reference);
  fChronoHr_Start(&Timer);
  fSetTick(0U);
  fCheckNs(3.0 * HR_NS_, fChronoHr_IntervalNs(&Timer));
  fSetTick(2U);
  fCheckNs(2.0 * HR_NS_, fChronoHr_IntervalNs(&Timer));
  fCheckNs(5.0 * HR_NS_, tocNs_(reference));
}

TEST(HrObject, TimeoutLatchesAtDeadlineAndClearsOnRestart) {
  timeNs_t timeout = (timeNs_t)(12.0 * HR_NS_);
  fChronoHr_StartTimeoutNs(&Timer, timeout);
  fSetTick(8U);
  TEST_ASSERT_FALSE(fChronoHr_IsTimeout(&Timer));
  fSetTick(9U);
  TEST_ASSERT_TRUE(fChronoHr_IsTimeout(&Timer));
  fSetTick(10U);
  TEST_ASSERT_TRUE(fChronoHr_IsTimeout(&Timer));
  fSetTick(HR_TOP_ - 2U);
  TEST_ASSERT_TRUE(fChronoHr_IsTimeout(&Timer));
  fChronoHr_StartTimeoutNs(&Timer, timeout);
  TEST_ASSERT_FALSE(fChronoHr_IsTimeout(&Timer));
  fChronoHr_Stop(&Timer);
  TEST_ASSERT_FALSE(fChronoHr_IsTimeout(&Timer));
  fCheckNs(0.0, fChronoHr_LeftNs(&Timer));
}

TEST(HrObject, LeftCountsDownAcrossWrap) {
  fChronoHr_StartTimeoutNs(&Timer, (timeNs_t)(12.0 * HR_NS_));
  fCheckNs(12.0 * HR_NS_, fChronoHr_LeftNs(&Timer));
  fSetTick(3U);
  fCheckNs(6.0 * HR_NS_, fChronoHr_LeftNs(&Timer));
  fSetTick(9U);
  fCheckNs(0.0, fChronoHr_LeftNs(&Timer));
  TEST_ASSERT_TRUE(fChronoHr_IsTimeout(&Timer));
  fSetTick(10U);
  fCheckNs(0.0, fChronoHr_LeftNs(&Timer));
}

TEST(HrObject, ZeroTimeoutExpiresImmediately) {
  fChronoHr_StartTimeoutNs(&Timer, 0U);
  TEST_ASSERT_TRUE(fChronoHr_IsTimeout(&Timer));
  fCheckNs(0.0, fChronoHr_LeftNs(&Timer));
}

/* The current API truncates fractional ticks. Record the observable boundary. */
TEST(HrObject, FractionalTimeoutTruncatesToWholeTicks) {
  fChronoHr_StartTimeoutNs(&Timer, (timeNs_t)(4.5 * HR_NS_));
  fSetTick(0U);
  TEST_ASSERT_FALSE(fChronoHr_IsTimeout(&Timer));
  fSetTick(1U);
  TEST_ASSERT_TRUE(fChronoHr_IsTimeout(&Timer));
}

TEST_GROUP_RUNNER(HrObject) {
#ifdef CHRONO_HR_USE_FULL_ASSERT
  RUN_TEST_CASE(HrObject, RejectsNullObjects);
#endif
  RUN_TEST_CASE(HrObject, StopFreezesElapsedAndRestartResetsIt);
  RUN_TEST_CASE(HrObject, IntervalUpdatesOnlyItsOwnStart);
  RUN_TEST_CASE(HrObject, TimeoutLatchesAtDeadlineAndClearsOnRestart);
  RUN_TEST_CASE(HrObject, LeftCountsDownAcrossWrap);
  RUN_TEST_CASE(HrObject, ZeroTimeoutExpiresImmediately);
  RUN_TEST_CASE(HrObject, FractionalTimeoutTruncatesToWholeTicks);
}

static void fRunTests(void) {
  RUN_TEST_GROUP(HrInit);
  if ((HR_TOP_ != 0U) && (HR_NS_ != 0.0)) {
    RUN_TEST_GROUP(HrTick);
    RUN_TEST_GROUP(HrObject);
  }
}

int fTestChronoHr_Run(int argc, const char *argv[]) {
  int result = UnityMain(argc, argv, fRunTests);
  (void)fChronoHr_Init(NULL);
  return result;
}

#ifdef TEST_CHRONO_HR_MAIN
int main(int argc, char *argv[]) {
  return fTestChronoHr_Run(argc, (const char **)argv);
}
#endif
