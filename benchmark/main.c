#include "stm32l432xx.h"
#include "chrono.h"
#include "hr/chrono_hr.h"
#include "long/chrono_long.h"

extern void __main(void);
/* Preserve the reset stack in r1. No heap or debugger semihosting. */
__attribute__((naked)) void __user_initial_stackheap(void) {
  __asm volatile ("movs r0, #0\n"
                  "movs r2, #0\n"
                  "movs r3, #0\n"
                  "bx lr");
}

void Reset_Handler(void) {
  SCB->CPACR |= 0xFUL << 20;
  __DSB();
  __ISB();
  __main();
}

static void fault(void) { for (;;) {} }
__attribute__((section("VECTORS"), used))
const uintptr_t vectors[] = {0x2000C000U, (uintptr_t)Reset_Handler,
                              (uintptr_t)fault, (uintptr_t)fault};

#if CHRONO_TICK_TYPE == TICK_TYPE_FUNCTION
static uint32_t readTimer(void) { return TIM2->CNT; }
#define SOURCE readTimer
#else
#define SOURCE (&TIM2->CNT)
#endif

#ifdef BENCH_DURATION
enum { SAMPLES = 101, ROWS = 33
#ifdef BENCH_DOUBLE
    + 2
#endif
#ifdef CHRONO_USE_FULL_ASSERT
    + 1
#ifdef BENCH_DOUBLE
    + 2
#endif
#endif
};
static volatile uint64_t durationUs = 17;
#ifdef BENCH_DOUBLE
static volatile double validUs = 17.25;
#endif
#ifdef CHRONO_USE_FULL_ASSERT
static volatile uint64_t overflowDurationUs = 10000000000ULL;
#ifdef BENCH_DOUBLE
static volatile double negativeUs = -1.0, overflowUs = 1.0e12;
#endif
#endif
static volatile tick_t x = 15, y = 25, sink;
static volatile double realTime;
#else
enum { SAMPLES = 101, ROWS = 24 };
#endif
volatile struct {
  uint32_t done, clock, flash, failures, baseSize, hrSize, longSize;
  uint32_t cycles[ROWS][SAMPLES];
} results;

#define TIME(call) do {                       \
  uint32_t begin = DWT->CYCCNT;               \
  __asm volatile ("" ::: "memory");           \
  call;                                       \
  __asm volatile ("" ::: "memory");           \
  uint32_t end = DWT->CYCCNT;                 \
  if (i != 0U) {                              \
    results.cycles[row][i - 1U] = end - begin;\
  }                                           \
  ++row;                                      \
} while (0)

static void prepare(uint32_t prescaler) {
  TIM2->CR1 = 0;
  TIM2->PSC = prescaler;
  TIM2->ARR = UINT32_MAX;
  /* Wait for the update to reset CNT before writing the starting sample. */
  TIM2->SR = 0;
  TIM2->EGR = TIM_EGR_UG;
  while ((TIM2->SR & TIM_SR_UIF) == 0U) {}
  TIM2->SR = 0;
  TIM2->CNT = 100;
  if (TIM2->CNT != 100U) {
    ++results.failures;
  }
}

static void wrap(void) {
  TIM2->CR1 = TIM_CR1_CEN;
  while (TIM2->CNT > 10000U) {}
  TIM2->CR1 = 0;
  __DSB();
}

int main(void) {
  RCC->CR |= RCC_CR_HSION;
  while (!(RCC->CR & RCC_CR_HSIRDY)) {}
  RCC->CFGR = RCC_CFGR_SW_HSI;
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI) {}
  RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN;
  (void)RCC->APB1ENR1;
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  results.clock = RCC->CFGR;
  results.flash = FLASH->ACR;
  results.baseSize = sizeof(sChrono);
  results.hrSize = sizeof(sChronoHr);
  results.longSize = sizeof(sChronoLong);

  for (unsigned i = 0; i <= SAMPLES; ++i) {
    unsigned row = 0;
    uint32_t mask;
    uint64_t before;
    sChrono base = {0};
    sChronoHr hr = {0};
    sChronoLong lng = {0};
    prepare(15);
    fChrono_Init(SOURCE);
    TIME((void)0);
    TIME(mask = __get_PRIMASK(); __disable_irq(); __set_PRIMASK(mask));
    TIME(fChrono_GetTick());
    TIME(fChrono_ContinuousMaker_Run());
    TIME(mask = __get_PRIMASK(); __disable_irq(); fChrono_ContinuousMaker_Run(); __set_PRIMASK(mask));
    TIME(fChrono_GetContinuousTick());
    TIME(fChrono_GetContinuousTickUs());
    TIME(fChrono_GetContinuousTickMs());
    TIME(fChrono_Start(&base));
    TIME(fChronoLong_Start(&lng));
    TIM2->CNT = 2100;
    TIME(fChrono_ElapsedUs(&base));
    TIME(fChronoLong_ElapsedMs(&lng));
    TIME(fChrono_Stop(&base));
    fChrono_StartTimeoutUs(&base, 10U);
    TIM2->CNT = 2110;
    TIME(fChrono_IsTimeout(&base));
    TIM2->CNT = UINT32_MAX - 15U;
    fChrono_ContinuousMaker_Run();
    wrap();
    TIME(before = fChrono_GetContinuousTick());
    TIME(fChrono_ContinuousMaker_Run());
    if (before != (1ULL << 32) + TIM2->CNT || before != fChrono_GetContinuousTick()) {
      ++results.failures;
    }
    prepare(0);
    fChronoHr_Init(SOURCE);
    TIME(fChronoHr_GetTick());
    TIME(fChronoHr_ContinuousMaker_Run());
    TIME(fChronoHr_GetContinuousTick());
    TIME(fChronoHr_GetContinuousTickNs());
    TIME(fChronoHr_Start(&hr));
    TIM2->CNT = 2100;
    TIME(fChronoHr_ElapsedNs(&hr));
    TIM2->CNT = UINT32_MAX - 15U;
    fChronoHr_ContinuousMaker_Run();
    wrap();
    TIME(before = fChronoHr_GetContinuousTick());
    TIME(fChronoHr_ContinuousMaker_Run());
#ifdef BENCH_DURATION
    const uint32_t ns = CHRONO_TICK_TO_NANOSECOND_COEF;
    const tick_t expected = 17000U / ns;
    TIME(sink = 17U);
    TIME(sink = (tick_t)durationUs);
    TIME(sink = fChrono_UsToTicks(17U));
    if (sink != expected) ++results.failures;
    TIME(sink = fChrono_UsToTicks(durationUs));
    if (sink != expected) ++results.failures;
#ifdef CHRONO_USE_FULL_ASSERT
    TIME(sink = fChrono_UsToTicks(overflowDurationUs));
    if (sink != 0U) ++results.failures;
#endif
    TIME(sink = fChrono_AddTicks(x, y));
    if (sink != 40U) ++results.failures;
    TIME(sink = fChrono_SubtractTicks(x, y));
    if (sink != UINT32_MAX - 9U) ++results.failures;
    TIME(sink = fChrono_TimeSpanTick(y, x));
    TIME(realTime = fChrono_TicksToUs(x));
    TIME(realTime = (double)x * ns / 1000.0);
#ifdef BENCH_DOUBLE
    TIME(sink = fChrono_UsToTicksDouble(17.25));
    if (sink != 17250U / ns) ++results.failures;
    TIME(sink = fChrono_UsToTicksDouble(validUs));
    if (sink != 17250U / ns) ++results.failures;
#ifdef CHRONO_USE_FULL_ASSERT
    TIME(sink = fChrono_UsToTicksDouble(negativeUs));
    if (sink != 0U) ++results.failures;
    TIME(sink = fChrono_UsToTicksDouble(overflowUs));
    if (sink != 0U) ++results.failures;
#endif
#endif
#endif
    if (row != ROWS || before != (1ULL << 32) + TIM2->CNT ||
        before != fChronoHr_GetContinuousTick()) {
      ++results.failures;
    }
  }
  results.done = 0x4348524FU;
  /* Keep SWD accessible for a hot-plug read after the benchmark. */
  for (;;) { __NOP(); }
}

