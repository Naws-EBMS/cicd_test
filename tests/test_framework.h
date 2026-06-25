/*
 * test_framework.h — a ~40-line single-header test framework.
 *
 * Real projects use Unity, Ceedling, GoogleTest, etc. We vendor this tiny one
 * so the project builds with zero downloads — keeping the CI example focused on
 * the *pipeline*, not on dependency fetching. Swapping in Unity later is easy.
 */
#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>

static int tests_run = 0;
static int tests_failed = 0;

#define CHECK(cond)                                                      \
    do {                                                                 \
        tests_run++;                                                     \
        if (!(cond)) {                                                   \
            tests_failed++;                                              \
            printf("  FAIL %s:%d  CHECK(%s)\n", __FILE__, __LINE__, #cond); \
        }                                                                \
    } while (0)

#define CHECK_EQ_INT(expected, actual)                                   \
    do {                                                                 \
        tests_run++;                                                     \
        long _e = (long)(expected), _a = (long)(actual);                 \
        if (_e != _a) {                                                  \
            tests_failed++;                                              \
            printf("  FAIL %s:%d  expected %ld, got %ld\n",              \
                   __FILE__, __LINE__, _e, _a);                          \
        }                                                                \
    } while (0)

#define RUN_TEST(fn)                                                     \
    do {                                                                 \
        printf("RUN  %s\n", #fn);                                        \
        fn();                                                            \
    } while (0)

#define TEST_REPORT()                                                    \
    (printf("\n%d checks, %d failed\n", tests_run, tests_failed),        \
     tests_failed == 0 ? 0 : 1)

#endif /* TEST_FRAMEWORK_H */
