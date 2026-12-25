#pragma once

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Algorithm/Comparison.h"
#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"
#include "../../Chrono/Clock/Clock.h"
#include "../../Random/Engine/Xoshiro.h"
#include "../../Random/Entropy/Entropy.h"
#include "../../Text/View/View.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(TEST_DISABLE_FUNCTION_TABLE) &&                                    \
    !defined(COSMERON_DISABLE_FT_Test)
#define COSMERON_DISABLE_FT_Test 1
#endif
#if defined(TEST_CONTEXT_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Test_Context)
#define COSMERON_DISABLE_FT_Test_Context 1
#endif
#if defined(TEST_ASSERT_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_Test_Assert)
#define COSMERON_DISABLE_FT_Test_Assert 1
#endif
#if defined(TEST_SUITE_DISABLE_FUNCTION_TABLE) &&                              \
    !defined(COSMERON_DISABLE_FT_Test_Suite)
#define COSMERON_DISABLE_FT_Test_Suite 1
#endif
#if defined(TEST_RUNNER_DISABLE_FUNCTION_TABLE) &&                             \
    !defined(COSMERON_DISABLE_FT_Test_Runner)
#define COSMERON_DISABLE_FT_Test_Runner 1
#endif
#if defined(TEST_BENCH_STATE_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Test_BenchState)
#define COSMERON_DISABLE_FT_Test_BenchState 1
#endif
#if defined(TEST_BENCHMARK_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Test_Benchmark)
#define COSMERON_DISABLE_FT_Test_Benchmark 1
#endif
#if defined(TEST_GEN_DISABLE_FUNCTION_TABLE) &&                                \
    !defined(COSMERON_DISABLE_FT_Test_Gen)
#define COSMERON_DISABLE_FT_Test_Gen 1
#endif
#if defined(TEST_PROPERTY_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Test_Property)
#define COSMERON_DISABLE_FT_Test_Property 1
#endif
#if defined(TEST_TEMPDIR_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Test_TempDir)
#define COSMERON_DISABLE_FT_Test_TempDir 1
#endif

/* ========================================================================== */
/* Internal Constants Table                                                   */
/* ========================================================================== */

#define TEST_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define TEST_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define TEST_INTERNAL_CONST_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(TEST_INTERNAL_CONST_COL_, FIELD) ROW

#define TEST_INTERNAL_CONST_TABLE(X)                                           \
  X((MAX_MESSAGE_LEN, 256))                                                    \
  X((INITIAL_CASE_CAPACITY, 16))                                               \
  X((DEFAULT_WARMUP_MS, 50))                                                   \
  X((DEFAULT_MIN_TIME_MS, 100))                                                \
  X((DEFAULT_MIN_ITERATIONS, 1))                                               \
  X((DEFAULT_BENCH_SAMPLES, 5))                                                \
  X((MAX_BENCH_SAMPLES, 64))                                                   \
  X((DEFAULT_PROPERTY_TRIALS, 100))                                            \
  X((NS_PER_MS, 1000000))                                                      \
  X((NS_PER_SEC, 1000000000))                                                  \
  X((SQRT_ITERS, 32))                                                          \
  X((EDGE_MODULO, 8))                                                          \
  X((TEMPDIR_PATH_MAX, 512))                                                   \
  X((TEMPDIR_LEAF_MAX, 128))

/* ========================================================================== */
/* Shared Internal Infrastructure                                             */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Test,
    INTERNAL(
        ENUM(Const, TEST_INTERNAL_CONST_TABLE),

        FUNCTION_INLINE(double, AbsF64, (double x), {
          return (x < 0.0) ? -x : x;
        }),

        FUNCTION_INLINE(double, SqrtF64, (double x), {
          if (x <= 0.0) {
            return 0.0;
          }
          double g = (x > 1.0) ? x : 1.0;
          for (int i = 0; i < (int)CNS(Test, Internal, SQRT_ITERS); ++i) {
            double next = 0.5 * (g + (x / g));
            if (next == g) {
              break;
            }
            g = next;
          }
          return g;
        }),

        FUNCTION_INLINE(const char *, CmpName, (CMPOUT cmp), {
          if (cmp == COMPARISON_CONST(LOWER)) {
            return "LOWER";
          }
          if (cmp == COMPARISON_CONST(EQUAL)) {
            return "EQUAL";
          }
          if (cmp == COMPARISON_CONST(HIGHER)) {
            return "HIGHER";
          }
          return "UNKNOWN";
        }),

        FUNCTION_INLINE(uint64_t, NowNs, (void), {
          MODULE_TYPE(Chrono, ClockPoint) pt;
          pt.nanoseconds = 0U;
          if (MODULE_FUNC(Chrono, Clock, Now)(&pt) != STATUS_CONST(SUCCESS)) {
            return 0U;
          }
          return pt.nanoseconds;
        }),

        PROCEDURE_INLINE(WriteJsonEscaped, (FILE *out, const char *str), {
          if (out == NULL) {
            return;
          }
          if (str == NULL) {
            (void)fputs("null", out);
            return;
          }
          (void)fputc('"', out);
          for (const unsigned char *p = (const unsigned char *)str; *p != 0U;
               ++p) {
            unsigned char ch = *p;
            if (ch == '"') {
              (void)fputs("\\\"", out);
            } else if (ch == '\\') {
              (void)fputs("\\\\", out);
            } else if (ch == '\b') {
              (void)fputs("\\b", out);
            } else if (ch == '\f') {
              (void)fputs("\\f", out);
            } else if (ch == '\n') {
              (void)fputs("\\n", out);
            } else if (ch == '\r') {
              (void)fputs("\\r", out);
            } else if (ch == '\t') {
              (void)fputs("\\t", out);
            } else if (ch < 0x20U) {
              (void)fprintf(out, "\\u%04x", (unsigned int)ch);
            } else {
              (void)fputc((int)ch, out);
            }
          }
          (void)fputc('"', out);
        }),

        PROCEDURE_INLINE(SortDoubles, (double *arr, size_t n), {
          if (arr == NULL || n < 2U) {
            return;
          }
          for (size_t i = 1U; i < n; ++i) {
            double key = arr[i];
            size_t j = i;
            while (j > 0U && arr[j - 1U] > key) {
              arr[j] = arr[j - 1U];
              --j;
            }
            arr[j] = key;
          }
        })
    )
));

/* EOF */
