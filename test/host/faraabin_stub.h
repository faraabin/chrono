/** Host-only adapter for the Faraabin macros used by chrono_fn.c.
 *  Copied to a temporary include directory as faraabin.h by run_tests.py.
 */
#ifndef TEST_FARAABIN_STUB_H
#define TEST_FARAABIN_STUB_H

#define FARAABIN_ENABLE
typedef void (*TestCommand)(void);
void TestRegister(const char *name, TestCommand command);
void TestParam(int count, const char *format, unsigned long *value);
void TestLoop(unsigned periodMs);
void TestPrint(const char *format, ...);
void fFaraabin_FlushBuffer(void);

#define FARAABIN_FUNCTION_GROUP_TYPE_DEF_(type) typedef type TestGroupType
#define FARAABIN_FUNCTION_GROUP_PROTOTYPE_(group) void group(void)
#define FARAABIN_FUNCTION_GROUP_(group, help) void group(void)
#define FARAABIN_FUNCTION_GROUP_ADD_(group, name) TestRegister(#name, group##_##name)
#define FARAABIN_FUNCTION_(group, name, help) static void group##_##name(void)
#define FARAABIN_FUNCTION_LOOP_ FARAABIN_FUNCTION_
#define FARAABIN_Function_LoopStartMs_(ms) TestLoop(ms);
#define FARAABIN_Function_LoopEnd_() ((void)0)
#define FARAABIN_Function_GetParam_ TestParam
#define FARAABIN_PrintfToFunction_ TestPrint
#define FARAABIN_FUNCTION_END_() return

#endif
