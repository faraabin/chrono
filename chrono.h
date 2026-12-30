/**
  ******************************************************************************
  * @file           : chrono.h
  * @brief          : Chrono module header file.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 FaraabinCo.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  *
  * https://faraabinco.ir/
  * https://github.com/FaraabinCo
  *
  ******************************************************************************
  @verbatim
  
  For more information on how to use this module, please refer to the implementation
  of the module in chrono.c file.

  @endverbatim
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef CHRONO_H
#define CHRONO_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "chrono_private.h"
#include "chrono_config.h"

/* Exported defines ----------------------------------------------------------*/
/**
 * @brief Type definitions for tick and time measurements.
 * 
 */
typedef tick_type   tick_t;
typedef timeS_type  timeS_t;
typedef timeMs_type timeMs_t;
typedef timeUs_type timeUs_t;

/**
 * @brief Define result type & value of chrono functions.
 * 
 */
typedef uint8_t chrono_res_t;

#define CHRONO_OK                       (0U)
#define CHRONO_ERROR_TICK_TOP_ZERO      (1U)
#define CHRONO_ERROR_TICK_TO_NS_ZERO    (2U)
#define CHRONO_ERROR_TICK_PTR_ERROR     (3U)
#define CHRONO_ERROR_NOT_INIT           (4U)
#define CHRONO_ERROR_TIME_NEGATIVE      (5U)
#define CHRONO_ERROR_TIME_OUT_OF_RANGE  (6U)

/* Exported macro ------------------------------------------------------------*/
/** @defgroup TIME_MACROS Time macros
 *  @{
 */

/**
 * @brief Returns current tick value as the number of ticks, since the start of the tick generator.
 *       
 */
#define tick_()		fChrono_GetTick()

/**
 * @brief Returns current tick value as microseconds.
 *       
 */
#define tickUs_()		(((uint64_t)tick_() * (uint64_t)CHRONO_TICK_TO_NANOSECOND_COEF) / (uint64_t)1000UL)

/**
 * @brief Returns current tick value as microseconds.
 *       
 */
#define tickMs_()		(((uint64_t)tick_() * (uint64_t)CHRONO_TICK_TO_NANOSECOND_COEF) / (uint64_t)1000000UL)

/**
 * @brief Returns current tick value as microseconds.
 *       
 */
#define tickS_()		(((uint64_t)tick_() * (uint64_t)CHRONO_TICK_TO_NANOSECOND_COEF) / (uint64_t)1000000000UL)

/**
 * @brief Returns the number of microseconds passed since the initialization of the chrono module.
 * @note The reentrancy requirements of fChrono_GetContinuousTick() apply.
 */
#define micros_()	fChrono_GetContinuousTickUs()

/**
 * @brief Returns the number of milliseconds passed since the initialization of the chrono module.
 * @note The reentrancy requirements of fChrono_GetContinuousTick() apply.
 */
#define millis_()	fChrono_GetContinuousTickMs()

/**
 * @brief Returns the number of seconds passed since the initialization of the chrono module.
 * @note The reentrancy requirements of fChrono_GetContinuousTick() apply.
 */
#define seconds_()	fChrono_GetContinuousTickS()

/**
 * @brief Generates a delay for the amount of time (in microseconds) specified as input parameter.
 * 
 */
#define delayMicroseconds_(delay_)	fChrono_DelayUs(delay_)

/**
 * @brief Generates a delay for the amount of time (in milliseconds) specified as input parameter.
 * 
 */
#define delayMilliseconds_(delay_)	fChrono_DelayMs(delay_)

/**
 * @brief Generates a delay for the amount of time (in second) specified as input parameter.
 * 
 */
#define delaySeconds_(delay_)	fChrono_DelayS(delay_)

/**
 * @brief Measures the elapsed time since the last call to tic_().
 *        The elapsed time can be retrieved using the tocUs_(), tocMs_() or tocS_() macros.
 * 
 */
#define tic_(name_) \
  sChrono __tic_toc_##name_##__;\
  fChrono_Start(&(__tic_toc_##name_##__))
  
#define tocUs_(name_) fChrono_ElapsedUs(&(__tic_toc_##name_##__))
#define tocMs_(name_) fChrono_ElapsedMs(&(__tic_toc_##name_##__))
#define tocS_(name_)  fChrono_ElapsedS(&(__tic_toc_##name_##__))

/** @} */ //End of TIME_MACROS

/* Exported types ------------------------------------------------------------*/
/**
  * @brief Definition of bool_t for misra compliance.
  * 
  */
#ifndef bool_t__
#define bool_t__

typedef bool bool_t;

#ifndef FALSE
#define FALSE ((bool_t)0)
#endif  //FALSE

#ifndef TRUE
#define TRUE  ((bool_t)1)
#endif  //TRUE

#endif  //bool_t

/**
  * @brief Definition of the Chrono object.
  * 
  * @note Users of the OBJECTIVE_API need to create a variable of type sChrono in their application.
  * 
  */
typedef struct {
  
  bool_t _run;        /*!< Holds the RUN state of the chrono object.
                           When this parameter is false, the chrono is in stop mode, and time measurement functions will return 0.
                           This parameter is private and is set by the chrono API. Users must not change its value. */

  tick_t _startTick;  /*!< Holds the start time of the chrono.
                           This parameter is private and is set by the chrono API. Users must not change its value. */

  tick_t _stopTick;   /*!< Holds the stop time of the chrono.
                           This parameter is private and is set by the chrono API. Users must not change its value. */

  tick_t _timeout;    /*!< Holds the timeout length.
                           This parameter is private and is set by the chrono API. Users must not change its value. */
  
  bool_t _isTimeout;  /*!< Holds the timeout state of the chrono object.
                           This parameter is private and is set by the chrono API. Users must not change its value. */
}sChrono;

/* Exported constants --------------------------------------------------------*/
/* Exported functions prototypes ---------------------------------------------*/

/** @defgroup INIT_FUNCTION Initialization functions
 *  @{
 */

/**
 * @brief Initializes chrono module in based on specified parameters.
 * 
 * @attention Only the pure tick arithmetic and duration conversions work before Init.
 * 
 * @param tickValue If module is configured with TICK_TYPE_VARIABLE, pointer to the memory location that contains the tick value,
 *                  otherwise pointer to the function that returns tick value.
 * @retval initStatus: returns 0 if successful and 1 if it fails.
 */

#if (CHRONO_TICK_TYPE == TICK_TYPE_VARIABLE)

  chrono_res_t fChrono_Init(volatile tick_t *tickValue);

#elif (CHRONO_TICK_TYPE == TICK_TYPE_FUNCTION)
  
  typedef tick_t(*fpTick_t)(void);
  chrono_res_t fChrono_Init(fpTick_t fGetTickValue);

#else

  #error "CHRONO_TICK_TYPE must be defined"

#endif
/** @} */ //End of INIT_FUNCTION

/** @defgroup FUNCTIONAL_API Functional API in chrono module
 *  @brief These functions don't require an object of type sChrono.
 *  @note See fChrono_ContinuousMaker_Run() and fChrono_GetContinuousTick() for concurrency requirements.
 *  @{
 */

/**
 * @brief Updates the overflow count used to generate continuous 64-bit ticks.
 *
 * @note Call periodically after successful initialization. The first interval
 *       starts at the counter sample taken by fChrono_Init().
 *
 * @attention The actual time between successive samples must be strictly less
 *            than one full counter period (CHRONO_TICK_TOP_VALUE + 1 ticks).
 *            Include interrupt latency, scheduling delays and jitter in this
 *            bound. A full period can pass without a detectable change in phase.
 *
 * @note Continuous tick getters do not update the overflow count. Calling
 *       them frequently cannot replace fChrono_ContinuousMaker_Run().
 *
 * @note A full-range 32-bit counter with a 1 us tick wraps every
 *       4294.967296 seconds (approximately 71.58 minutes).
 *
 * @attention On a single core, call the maker from one execution context
 *            that cannot preempt any continuous tick getter. In bare-metal
 *            applications, use the main loop.
 *
 * @note The caller must protect the entire maker call with a critical section
 *       that prevents all continuous tick getters, including indirect calls
 *       from ISRs, from preempting it. Save and restore the previous interrupt
 *       mask. A mask that leaves a reader enabled is insufficient.
 *
 * @note The tick source must provide a coherent, atomic sample. Keep
 *       initialization and time adjustment (including the tick source write)
 *       exclusive with respect to the maker and all continuous tick getters.
 */
void fChrono_ContinuousMaker_Run(void);

/**
 * @brief Reports whether the integer tick count per microsecond is nonzero.
 * @return TRUE after successful initialization if the count is nonzero.
 * @note For exact conversion, the positive tick period in nanoseconds must
 *       divide 1000 evenly. This function does not check the remainder.
 */
bool_t fChrono_IsTickUsAvailable(void);

/**
 * @brief Reports whether the integer tick count per millisecond is nonzero.
 * @return TRUE after successful initialization if the count is nonzero.
 * @note For exact conversion, the positive tick period in nanoseconds must
 *       divide 1000000 evenly. This function does not check the remainder.
 */
bool_t fChrono_IsTickMsAvailable(void);

/**
 * @brief Reports whether the integer tick count per second is nonzero.
 * @return TRUE after successful initialization if the count is nonzero.
 * @note For exact conversion, the positive tick period in nanoseconds must
 *       divide 1000000000 evenly. This function does not check the remainder.
 */
bool_t fChrono_IsTickSAvailable(void);

/**
 * @brief Get ram usage by module.
 * 
 * @retval ram usage in byte.
 */
uint32_t fChrono_GetRamUsage(void);

/** @defgroup SET_TIME
 *  @ingroup FUNCTIONAL_API
 *  @brief Allows the user to compute the raw tick value needed to make the chrono module report a desired time.
 *  @{
 */

/**
 * @brief Computes the internal state and the raw tick value needed for the chrono module to report the
 *        given time, and writes that raw tick value to *pTickValue.
 * 
 * @note This function does NOT touch the tick generator itself (no hardware register write, no call through
 *       fpTick_t). It only updates chrono's own internal overflow counter and hands back, via pTickValue, the
 *       raw tick value the user must write into their own tick generator right afterwards (e.g. assign it to
 *       the hardware timer's counter register, or pass it to whatever mechanism updates the value returned by
 *       the TICK_TYPE_FUNCTION getter). This keeps the module usable the same way regardless of CHRONO_TICK_TYPE,
 *       and leaves any hardware-specific steps (e.g. stopping/restarting a timer before writing its counter) to
 *       the caller.
 * 
 * @attention Exclude the maker and all continuous tick getters before calling
 *            this function. On success, immediately write the returned tick
 *            to the source before allowing those calls to resume.
 * 
 * @attention This changes the raw tick value "under the feet" of any sChrono objects that are currently
 *            running (elapsed/interval/timeout measurements). Their results will be invalid after this call.
 *            Only call this right after fChrono_Init(), or make sure no measurement is in progress.
 * 
 * @param timeS The desired time, in seconds, as a double (e.g. 12.345). Must not be negative.
 * @param pTickValue Pointer to a tick_t variable that will receive the raw tick value to write to the tick generator.
 * @retval result: CHRONO_OK on success, otherwise one of the CHRONO_ERROR_* codes.
 */
chrono_res_t fChrono_SetTimeS(double timeS, tick_t *pTickValue);

/** @} */ //End of SET_TIME

/**
 * @brief Get current tick.
 * 
 * @retval tick: Normalized tick (increases even for a down-counter)
 */
tick_t fChrono_GetTick(void);

/**
 * @brief Returns the continuous 64-bit tick count starting at the normalized
 *        counter value sampled by fChrono_Init().
 * @note A pending overflow is included without modifying the overflow count
 *       or the last sample stored by the maker.
 * @attention Observe the sampling interval specified by fChrono_ContinuousMaker_Run().
 * @note On a single core, continuous tick getters may preempt one another
 *       without an additional critical section if the tick source supports
 *       re-entrant reads and all concurrency requirements of
 *       fChrono_ContinuousMaker_Run() are met.
 * @return Continuous tick count.
 * @see fChrono_ContinuousMaker_Run
 */
uint64_t fChrono_GetContinuousTick(void);

/**
 * @brief Returns continuous time in microseconds.
 * @attention Observe the sampling interval specified by fChrono_ContinuousMaker_Run().
 * @see fChrono_GetContinuousTick
 */
uint64_t fChrono_GetContinuousTickUs(void);

/**
 * @brief Returns continuous time in milliseconds.
 * @attention Observe the sampling interval specified by fChrono_ContinuousMaker_Run().
 * @see fChrono_GetContinuousTick
 */
uint64_t fChrono_GetContinuousTickMs(void);

/**
 * @brief Returns continuous time in seconds.
 * @attention Observe the sampling interval specified by fChrono_ContinuousMaker_Run().
 * @see fChrono_GetContinuousTick
 */
uint64_t fChrono_GetContinuousTickS(void);

/**
 * @brief Returns continuous time including the initial counter value.
 * @attention Observe the sampling interval specified by fChrono_ContinuousMaker_Run().
 * @note The reentrancy requirements of fChrono_GetContinuousTick() apply.
 * @retval timeLength: Continuous time in seconds or milliseconds.
 */
double fChrono_GetTimeS(void);
double fChrono_GetTimeMs(void);

/**
 * @brief Get Tick top value.
 * 
 * @retval topValue: Tick top value
 */
tick_t fChrono_GetTickTopValue(void);

/**
 * @brief Get Tick init value.
 * 
 * @retval topValue: Tick init value
 */
tick_t fChrono_GetTickInitValue(void);

/**
 * @brief Returns the coefficient for converting one tick to nanoseconds.
 * 
 * @retval tickToNsCoef: Tick-to-nanoseconds coefficient
 */
uint32_t fChrono_GetTickToNsCoef(void);

/**
 * @brief Returns the pointer to the tick generator.
 * 
 * @retval tickPointer: Pointer to the tick generator.
 */
#if (CHRONO_TICK_TYPE == TICK_TYPE_VARIABLE)

  volatile tick_t* fChrono_GetTickPointer(void);

#elif (CHRONO_TICK_TYPE == TICK_TYPE_FUNCTION)

  fpTick_t fChrono_GetTickPointer(void);

#else

  #error "CHRONO_TICK_TYPE must be defined"

#endif

/**
 * @brief Returns the maximum measurable time interval that can be counted by the tick generator until it reaches its top value.
 * 
 * @retval maxTime: Maximum measurable time interval
 */

/** @defgroup MAX_MEASURABLE_TIME
 *  @ingroup FUNCTIONAL_API
 *  @brief These functions return the maximum time interval that can be measured with the tick generator, until the tick generator reaches its top value.
 *  @{
 */
timeS_t fChrono_GetMaxMeasurableTimeS(void);
timeMs_t fChrono_GetMaxMeasurableTimeMs(void);
timeUs_t fChrono_GetMaxMeasurableTimeUs(void);

/** @} */ //End of MAX_MEASURABLE_TIME

/** @defgroup TIME_SPAN
 *  @ingroup FUNCTIONAL_API
 *  @brief These functions return the time length between two time ticks.
 *  @{
 */
/**
 * @brief Return elapsed ticks without reading the counter or checking Init.
 * @param startTick Earlier normalized tick, as returned by fChrono_GetTick().
 * @param endTick Later normalized tick from the same counter configuration.
 * @pre Both samples are in [0, CHRONO_TICK_TOP_VALUE] and less than one
 *      counter period apart. The positive TOP must fit in unsigned tick_t.
 * @note Equal samples return zero. This calculation is valid before
 *       fChrono_Init() even when CHRONO_USE_FULL_ASSERT is enabled.
 */
CHRONO_STATIC_INLINE tick_t fChrono_TimeSpanTick(tick_t startTick, tick_t endTick) {

  return (((tick_t)CHRONO_TICK_TOP_VALUE == (tick_t)-1) || (endTick >= startTick))
      ? (tick_t)(endTick - startTick)
      : (tick_t)((tick_t)CHRONO_TICK_TOP_VALUE - (startTick - endTick) + 1U);
}

timeS_t fChrono_TimeSpanS(tick_t startTick, tick_t endTick);
timeMs_t fChrono_TimeSpanMs(tick_t startTick, tick_t endTick);
timeUs_t fChrono_TimeSpanUs(tick_t startTick, tick_t endTick);

/** @} */ //End of TIME_SPAN

/** @defgroup TICK_ARITHMETIC Tick arithmetic and duration conversions
 *  @ingroup FUNCTIONAL_API
 *  @brief Pure operations using configuration constants, independent of Init,
 *         counter direction and hardware. Use the same configuration in all units.
 *  @{
 */

/**
 * @brief Advance a normalized tick modulo TOP + 1.
 * @pre Both arguments are in [0, TOP]. Positive TOP must fit in tick_t.
 */
CHRONO_STATIC_INLINE tick_t fChrono_AddTicks(tick_t tick, tick_t duration) {

  const tick_t gap = (tick_t)(CHRONO_TICK_TOP_VALUE - tick);
  /* Unsigned addition also avoids signed promotions of narrow tick types. */
  return (((tick_t)CHRONO_TICK_TOP_VALUE == (tick_t)-1) || (duration <= gap))
      ? (tick_t)(0U + tick + duration)
      : (tick_t)(duration - gap - 1U);
}

/**
 * @brief Move a normalized tick back by duration modulo TOP + 1.
 * @pre Both arguments are in [0, TOP]. Positive TOP must fit in tick_t.
 */
CHRONO_STATIC_INLINE tick_t fChrono_SubtractTicks(tick_t tick, tick_t duration) {

  return fChrono_TimeSpanTick(duration, tick);
}

/**
 * @name Tick durations to real time
 * @brief Accept any tick_t duration and a positive uint32_t tick period in ns.
 * @note The scale is rounded to double before multiplication. Binary64 cannot
 *       distinguish all consecutive integer ticks above 2^53.
 * @{
 */
/** @brief Convert ticks to nanoseconds. */
CHRONO_STATIC_INLINE double fChrono_TicksToNs(tick_t ticks) {
  return (double)ticks * (double)CHRONO_TICK_TO_NANOSECOND_COEF;
}

/** @brief Convert ticks to microseconds. */
CHRONO_STATIC_INLINE double fChrono_TicksToUs(tick_t ticks) {
  return (double)ticks * ((double)CHRONO_TICK_TO_NANOSECOND_COEF / 1000.0);
}

/** @brief Convert ticks to milliseconds. */
CHRONO_STATIC_INLINE double fChrono_TicksToMs(tick_t ticks) {
  return (double)ticks * ((double)CHRONO_TICK_TO_NANOSECOND_COEF / 1000000.0);
}

/** @brief Convert ticks to seconds. */
CHRONO_STATIC_INLINE double fChrono_TicksToS(tick_t ticks) {
  return (double)ticks * ((double)CHRONO_TICK_TO_NANOSECOND_COEF / 1000000000.0);
}
/** @} */

/**
 * @name Integer durations to ticks
 * @brief Multiply by nanoseconds per unit, then divide by the tick period.
 * @pre The duration in nanoseconds must fit in uint64_t, even with full
 *      assertions. The truncated tick count must not exceed TOP.
 * @return Whole ticks. With CHRONO_USE_FULL_ASSERT, a result above TOP
 *         returns zero, which is also a valid tick count.
 * @{
 */
/** @brief Convert nanoseconds to whole ticks. */
CHRONO_STATIC_INLINE tick_t fChrono_NsToTicks(uint64_t timeNs) {
  const uint32_t nsPerTick = CHRONO_TICK_TO_NANOSECOND_COEF;
#ifdef CHRONO_USE_FULL_ASSERT
  if((nsPerTick == 0U) || (CHRONO_TICK_TOP_VALUE == 0U)) {
    return 0U;
  }
#endif
  const uint64_t ticks = timeNs / nsPerTick;
#ifdef CHRONO_USE_FULL_ASSERT
  if(ticks > CHRONO_TICK_TOP_VALUE) {
    return 0U;
  }
#endif
  return (tick_t)ticks;
}

/** @brief Convert microseconds to whole ticks. */
CHRONO_STATIC_INLINE tick_t fChrono_UsToTicks(uint64_t timeUs) {
  const uint32_t nsPerTick = CHRONO_TICK_TO_NANOSECOND_COEF;
#ifdef CHRONO_USE_FULL_ASSERT
  if((nsPerTick == 0U) || (CHRONO_TICK_TOP_VALUE == 0U)) {
    return 0U;
  }
#endif
  const uint64_t ticks = timeUs * 1000U / nsPerTick;
#ifdef CHRONO_USE_FULL_ASSERT
  if(ticks > CHRONO_TICK_TOP_VALUE) {
    return 0U;
  }
#endif
  return (tick_t)ticks;
}

/** @brief Convert milliseconds to whole ticks. */
CHRONO_STATIC_INLINE tick_t fChrono_MsToTicks(uint64_t timeMs) {
  const uint32_t nsPerTick = CHRONO_TICK_TO_NANOSECOND_COEF;
#ifdef CHRONO_USE_FULL_ASSERT
  if((nsPerTick == 0U) || (CHRONO_TICK_TOP_VALUE == 0U)) {
    return 0U;
  }
#endif
  const uint64_t ticks = timeMs * 1000000U / nsPerTick;
#ifdef CHRONO_USE_FULL_ASSERT
  if(ticks > CHRONO_TICK_TOP_VALUE) {
    return 0U;
  }
#endif
  return (tick_t)ticks;
}

/** @brief Convert seconds to whole ticks. */
CHRONO_STATIC_INLINE tick_t fChrono_SToTicks(uint64_t timeS) {
  const uint32_t nsPerTick = CHRONO_TICK_TO_NANOSECOND_COEF;
#ifdef CHRONO_USE_FULL_ASSERT
  if((nsPerTick == 0U) || (CHRONO_TICK_TOP_VALUE == 0U)) {
    return 0U;
  }
#endif
  const uint64_t ticks = timeS * 1000000000U / nsPerTick;
#ifdef CHRONO_USE_FULL_ASSERT
  if(ticks > CHRONO_TICK_TOP_VALUE) {
    return 0U;
  }
#endif
  return (tick_t)ticks;
}

/** @} */

/**
 * @name Floating-point durations to ticks
 * @brief Discard the fractional tick after conversion in double.
 * @pre Finite nonnegative duration with a truncated result in [0, TOP].
 * @return Whole ticks. With CHRONO_USE_FULL_ASSERT, invalid values return
 *         zero. Test the range before casting, since 2^64 cannot fit in
 *         uint64_t and some 64-bit TOP values are not exact in double.
 * @{
 */
/* Exclusive upper bound for a safe double-to-uint64_t conversion. */
#define CHRONO_UINT64_LIMIT_ 18446744073709551616.0

/** @brief Convert fractional nanoseconds to whole ticks. */
CHRONO_STATIC_INLINE tick_t fChrono_NsToTicksDouble(double timeNs) {
  const uint32_t nsPerTick = CHRONO_TICK_TO_NANOSECOND_COEF;
#ifdef CHRONO_USE_FULL_ASSERT
  if((nsPerTick == 0U) || (CHRONO_TICK_TOP_VALUE == 0U)) {
    return 0U;
  }
#endif
  const double ticks = timeNs / nsPerTick;
#ifdef CHRONO_USE_FULL_ASSERT
  if(!((ticks >= 0.0) && (ticks < CHRONO_UINT64_LIMIT_))) {
    return 0U;
  }
  const uint64_t whole = (uint64_t)ticks;
  return (whole <= CHRONO_TICK_TOP_VALUE) ? (tick_t)whole : (tick_t)0U;
#else
  return (tick_t)ticks;
#endif
}

/** @brief Convert fractional microseconds to whole ticks. */
CHRONO_STATIC_INLINE tick_t fChrono_UsToTicksDouble(double timeUs) {
  const uint32_t nsPerTick = CHRONO_TICK_TO_NANOSECOND_COEF;
#ifdef CHRONO_USE_FULL_ASSERT
  if((nsPerTick == 0U) || (CHRONO_TICK_TOP_VALUE == 0U)) {
    return 0U;
  }
#endif
  const double ticks = timeUs * 1000.0 / nsPerTick;
#ifdef CHRONO_USE_FULL_ASSERT
  if(!((ticks >= 0.0) && (ticks < CHRONO_UINT64_LIMIT_))) {
    return 0U;
  }
  const uint64_t whole = (uint64_t)ticks;
  return (whole <= CHRONO_TICK_TOP_VALUE) ? (tick_t)whole : (tick_t)0U;
#else
  return (tick_t)ticks;
#endif
}

/** @brief Convert fractional milliseconds to whole ticks. */
CHRONO_STATIC_INLINE tick_t fChrono_MsToTicksDouble(double timeMs) {
  const uint32_t nsPerTick = CHRONO_TICK_TO_NANOSECOND_COEF;
#ifdef CHRONO_USE_FULL_ASSERT
  if((nsPerTick == 0U) || (CHRONO_TICK_TOP_VALUE == 0U)) {
    return 0U;
  }
#endif
  const double ticks = timeMs * 1000000.0 / nsPerTick;
#ifdef CHRONO_USE_FULL_ASSERT
  if(!((ticks >= 0.0) && (ticks < CHRONO_UINT64_LIMIT_))) {
    return 0U;
  }
  const uint64_t whole = (uint64_t)ticks;
  return (whole <= CHRONO_TICK_TOP_VALUE) ? (tick_t)whole : (tick_t)0U;
#else
  return (tick_t)ticks;
#endif
}

/** @brief Convert fractional seconds to whole ticks. */
CHRONO_STATIC_INLINE tick_t fChrono_SToTicksDouble(double timeS) {
  const uint32_t nsPerTick = CHRONO_TICK_TO_NANOSECOND_COEF;
#ifdef CHRONO_USE_FULL_ASSERT
  if((nsPerTick == 0U) || (CHRONO_TICK_TOP_VALUE == 0U)) {
    return 0U;
  }
#endif
  const double ticks = timeS * 1000000000.0 / nsPerTick;
#ifdef CHRONO_USE_FULL_ASSERT
  if(!((ticks >= 0.0) && (ticks < CHRONO_UINT64_LIMIT_))) {
    return 0U;
  }
  const uint64_t whole = (uint64_t)ticks;
  return (whole <= CHRONO_TICK_TOP_VALUE) ? (tick_t)whole : (tick_t)0U;
#else
  return (tick_t)ticks;
#endif
}
#undef CHRONO_UINT64_LIMIT_
/** @} */
/** @} */ //End of TICK_ARITHMETIC

/** @defgroup DELAY
 *  @ingroup FUNCTIONAL_API
 *  @brief These functions generate delay.
 *  @note Input values are subject to the range of the underlying time types `timeS_t`, `timeMs_t` and `timeUs_t`.
 *        Do not pass values larger than the maximum representable delay for the configured types.
 *        For example:
 *        - If `timeUs_t` is `uint16_t`, the maximum delay in microseconds is (UINT16_MAX_VALUE / (1000U / CHRONO_TICK_TO_NANOSECOND_COEF)).
 *        - If `timeMs_t` is `uint32_t`, the maximum delay in milliseconds is (UINT32_MAX_VALUE / (1000000U / CHRONO_TICK_TO_NANOSECOND_COEF)).
 *        - If `timeS_t` is `uint64_t`, the maximum delay in seconds is (UINT64_MAX_VALUE / (1000000000UL / CHRONO_TICK_TO_NANOSECOND_COEF)).
 *        And in general if `timeX_t` has max value of timeX_t_MAX_VALUE, maximum delay will be (timeX_t_MAX_VALUE / TICK_TO_TIME_X_COEF).
 *  @{
 */
void fChrono_DelayS(timeS_t delayS);
void fChrono_DelayMs(timeMs_t delayMs);
void fChrono_DelayUs(timeUs_t delayUs);

/** @} */ //End of DELAY

/** @defgroup OBJECTIVE_API Objective API in the chrono module
 *  @brief These functions require an object of type sChrono. Users must declare one to use this API.
 *  @{
 */

/** @defgroup CHRONO_CMD
 *  @ingroup OBJECTIVE_API
 *  @brief These functions are used to start and stop the chrono object. fChrono_Start() puts object in run state for time measurement and
 *         fChrono_Stop() stops the chrono object.
 *  @{
 */
void fChrono_Start(sChrono * const me);
void fChrono_Stop(sChrono * const me);

/** @} */ //End of DELAY

/** @defgroup ELAPSED
 *  @ingroup FUNCTIONAL_API
 *  @brief These functions return the elapsed time since the start of the measurement using fChrono_Start().
 *  @{
 */
timeS_t fChrono_ElapsedS(sChrono const * const me);
timeMs_t fChrono_ElapsedMs(sChrono const * const me);
timeUs_t fChrono_ElapsedUs(sChrono const * const me);

/** @} */ //End of ELAPSED

/** @defgroup LEFT
 *  @ingroup FUNCTIONAL_API
 *  @brief These functions return the remaining time until the chrono object reaches its timeout.
 *  @{
 */
timeS_t fChrono_LeftS(sChrono * const me);
timeMs_t fChrono_LeftMs(sChrono * const me);
timeUs_t fChrono_LeftUs(sChrono * const me);

/** @} */ //End of LEFT

/** @defgroup TIMEOUT
 *  @ingroup FUNCTIONAL_API
 *  @brief These functions are used for measuring timeout.
 *  @note Input values are subject to the range of the underlying time types `timeS_t`, `timeMs_t` and `timeUs_t`.
 *        Do not pass values larger than the maximum representable timeout for the configured types.
 *        For example:
 *        - If `timeUs_t` is `uint16_t`, the maximum timeout in microseconds is (UINT16_MAX_VALUE / (1000U / CHRONO_TICK_TO_NANOSECOND_COEF)).
 *        - If `timeMs_t` is `uint32_t`, the maximum timeout in milliseconds is (UINT32_MAX_VALUE / (1000000U / CHRONO_TICK_TO_NANOSECOND_COEF)).
 *        - If `timeS_t` is `uint64_t`, the maximum timeout in seconds is (UINT64_MAX_VALUE / (1000000000UL / CHRONO_TICK_TO_NANOSECOND_COEF)).
 *        And in general if `timeX_t` has max value of timeX_t_MAX_VALUE, maximum timeout will be (timeX_t_MAX_VALUE / TICK_TO_TIME_X_COEF).
 *  @{
 */
void fChrono_StartTimeoutS(sChrono * const me, timeS_t timeout);
void fChrono_StartTimeoutMs(sChrono * const me, timeMs_t timeout);
void fChrono_StartTimeoutUs(sChrono * const me, timeUs_t timeout);
bool_t fChrono_IsTimeout(sChrono * const me);

/** @} */ //End of TIMEOUT

/** @defgroup INTERVAL
 *  @ingroup FUNCTIONAL_API
 *  @brief These functions return the time interval between two consecutive calls.
 *  @{
 */
timeS_t fChrono_IntervalS(sChrono * const me);
timeMs_t fChrono_IntervalMs(sChrono * const me);
timeUs_t fChrono_IntervalUs(sChrono * const me);

/** @} */ //End of INTERVAL

/** @} */ //End of OBJECTIVE_API

/* Exported variables --------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* CHRONO_H */

/************************ Copyright (c) 2024 FaraabinCo *****END OF FILE****/
