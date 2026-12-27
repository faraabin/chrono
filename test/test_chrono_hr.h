/** @file test_chrono_hr.h
 *  @brief ChronoHr Unity Fixture entry point. See LICENSE.
 */
#ifndef TEST_CHRONO_HR_H
#define TEST_CHRONO_HR_H

#ifdef __cplusplus
extern "C" {
#endif

/** Runs the suite with a simulated tick source. Reinitialize HR before application use. */
int fTestChronoHr_Run(int argc, const char *argv[]);

#ifdef __cplusplus
}
#endif

#endif /* TEST_CHRONO_HR_H */
