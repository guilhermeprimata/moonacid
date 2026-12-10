/* Minimal C11 header-only unit test harness for MOONACID (MIT/Public Domain) */
#ifndef MNA_TEST_H
#define MNA_TEST_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int mna_test_failures = 0;
static int mna_test_total    = 0;

#define MNA_TEST(name) static void name(void)

#define MNA_RUN_TEST(name) do { \
    int prev_fail = mna_test_failures; \
    mna_test_total++; \
    name(); \
    if (mna_test_failures == prev_fail) { \
        printf("[PASS] %s\n", #name); \
    } else { \
        printf("[FAIL] %s\n", #name); \
    } \
} while (0)

#define MNA_ASSERT_TRUE(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "  ASSERT_TRUE failed at %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        mna_test_failures++; \
        return; \
    } \
} while (0)

#define MNA_ASSERT_FALSE(cond) MNA_ASSERT_TRUE(!(cond))

#define MNA_ASSERT_EQ_INT(a, b) do { \
    long long va = (long long)(a); \
    long long vb = (long long)(b); \
    if (va != vb) { \
        fprintf(stderr, "  ASSERT_EQ_INT failed at %s:%d: %lld != %lld\n", __FILE__, __LINE__, va, vb); \
        mna_test_failures++; \
        return; \
    } \
} while (0)

#define MNA_ASSERT_NEAR(a, b, eps) do { \
    double va = (double)(a); \
    double vb = (double)(b); \
    double ve = (double)(eps); \
    if (fabs(va - vb) > ve || !isfinite(va)) { \
        fprintf(stderr, "  ASSERT_NEAR failed at %s:%d: %.6f vs %.6f (eps %.6f)\n", \
                __FILE__, __LINE__, va, vb, ve); \
        mna_test_failures++; \
        return; \
    } \
} while (0)

#define MNA_TEST_SUMMARY() do { \
    printf("Tests run: %d, Failures: %d\n", mna_test_total, mna_test_failures); \
    return (mna_test_failures == 0) ? 0 : 1; \
} while (0)

#endif /* MNA_TEST_H */
