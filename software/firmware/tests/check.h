#ifndef CHECK_H
#define CHECK_H
#include <math.h>
#include <stdio.h>
extern int g_fail, g_count;
#define CHECK(c) do { g_count++; if (!(c)) { g_fail++; \
    printf("GAGAL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
#define NEAR(a, b, tol) do { double a_ = (double)(a), b_ = (double)(b); g_count++; \
    if (!(fabs(a_ - b_) <= (double)(tol))) { g_fail++; \
    printf("GAGAL %s:%d: %s = %g, harusnya %g\n", __FILE__, __LINE__, #a, a_, b_); } } while (0)
#endif
