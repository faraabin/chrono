/**
  ******************************************************************************
  * @file           : chrono_config.h
  * @brief          : Chrono module configuration file.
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
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef CHRONO_CONFIG_H
#define CHRONO_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "chrono_private.h"

#include <stdint.h>

/* Exported defines ----------------------------------------------------------*/
/* Use integer preprocessor expressions for source, direction, TOP and period.
 * Choose an unsigned 8/16/32/64-bit tick_type wide enough to hold TOP. */
/**
  * @brief Selects the method to read the current tick: from a memory address (hardware tick) or by calling a function (software tick).
  *
  * @note As an example if a timer generates the tick and reading its counter register is possible, set CHRONO_TICK_TYPE to TICK_TYPE_VARIABLE.
  *
  * @note If reading tick value from the an address in memory is not possible, and a function will return current tick value,
  *       set CHRONO_TICK_TYPE to TICK_TYPE_FUNCTION. In this case, chrono module will call this function whenever it needs to get the tick.
  */
 #define CHRONO_TICK_TYPE  TICK_TYPE_VARIABLE

/**
 * @brief Set the top value that the tick generator can count.
 * 
 * @note For example, if you have a timer that counts upto 0xFFFFFFFFU, CHRONO_TICK_TOP_VALUE should be this value.
 * 
 */
#define CHRONO_TICK_TOP_VALUE   (0xFFFFFFFFU)

/**
 * @brief Duration of one counter tick in nanoseconds (positive integer).
 *
 * @note The standalone duration conversions accept any positive uint32_t
 *       period in ns. The existing timer APIs use integer conversion factors.
 *       Choose a tick period that divides each required time unit exactly.
 *       For a tick period of T nanoseconds, the conditions are:
 * @code
 *   Microseconds:       1000 % T == 0
 *   Milliseconds:    1000000 % T == 0
 *   Seconds:      1000000000 % T == 0
 * @endcode
 *
 * @note Counter rates of 1 MHz, 10 MHz and 100 MHz correspond to tick
 *       periods of 1000 ns, 100 ns and 10 ns, respectively.
 *       fChrono_GetTimeS() and fChrono_GetTimeMs() require exact
 *       microsecond conversion because both use fChrono_GetContinuousTickUs().
 */
#define CHRONO_TICK_TO_NANOSECOND_COEF  (100U)

/**
  * @brief Select the counter mode of the tick generator.
  *
  * @note If the counter starts from zero to CHRONO_TICK_TOP_VALUE then define it as TICK_COUNTERMODE_UP.
  * 
  * @note if it counts downward from CHRONO_TICK_TOP_VALUE to zero then define it as TICK_COUNTERMODE_DOWN.
  */
#define CHRONO_TICK_COUNTERMODE TICK_COUNTERMODE_UP

/**
 * @brief Enable runtime checks on conversion results. Integer inputs must
 *        fit in uint64_t after scaling to nanoseconds in both modes.
 *        With checks disabled, callers must also ensure valid inputs and range.
 *        This switch does not disable build-time configuration validation.
 * 
 */
#define CHRONO_USE_FULL_ASSERT

/**
 * @brief User typedefs for measurements in chrono module.
 * 
 * @note Modify these types based on your application.
 * @note These types must be one of the stdint unsigned types.
 * 
 */
#define tick_type    uint32_t
#define timeS_type   uint32_t
#define timeMs_type  uint32_t
#define timeUs_type  uint32_t

#ifdef __cplusplus
}
#endif

#endif /* CHRONO_CONFIG_H */

/************************ © COPYRIGHT FaraabinCo *****END OF FILE****/
