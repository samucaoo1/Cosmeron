#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Outcome X-Macro Table                                                      */
/* ========================================================================== */

#define TEST_OUTCOME_COL_NAME(NAME, VALUE) NAME
#define TEST_OUTCOME_COL_VALUE(NAME, VALUE) VALUE
#define TEST_OUTCOME_GET(FIELD, ROW)                                           \
  PP_OP_CAT2(TEST_OUTCOME_COL_, FIELD) ROW

#define TEST_OUTCOME_TABLE(X)                                                  \
  X((PASS, 0))                                                                 \
  X((FAIL, 1))                                                                 \
  X((SKIP, 2))

/* ========================================================================== */
/* Declarations: Test_Outcome, Test_TFailure, Test_TContext, Test_Assert      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Test,
    ENUM_EX(Outcome, TEST_OUTCOME_TABLE, QUALIFIED),

    STRUCT(Failure,
        FIELDS(
            const char *file;
            uint32_t line;
            const char *expression;
            char message[CNS(Test, Internal, MAX_MESSAGE_LEN)];
        )
    ),

    OBJECT(Context,
        FIELDS(
            const char *suiteName;
            const char *caseName;
            size_t passedAssertions;
            size_t failedAssertions;
            bool skipped;
            const char *skipReason;
            bool failFast;
            bool hasFailure;
            MODULE_TYPE(Test, Failure) firstFailure;
        ),
        PROCEDURE(Reset,
                  (const char *suiteName, const char *caseName, bool failFast)),
        PROCEDURE(RecordPass, ()),
        PROCEDURE(RecordFailure,
                  (const char *file, uint32_t line, const char *expression,
                   const char *message)),
        PROCEDURE(Skip, (const char *reason)),
        CONST_PREDICATE_INLINE(HasFailed, (), {
          return self != NULL && self->failedAssertions > 0U;
        }),
        CONST_PREDICATE_INLINE(IsSkipped, (), {
          return self != NULL && self->skipped;
        }),
        CONST_FUNCTION_INLINE(size_t, AssertionCount, (), {
          return self != NULL
                     ? (self->passedAssertions + self->failedAssertions)
                     : 0U;
        }),
        CONST_FUNCTION_INLINE(size_t, FailureCount, (), {
          return self != NULL ? self->failedAssertions : 0U;
        })
    ),

    PACKAGE(Assert,
        PREDICATE(IsTrue,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, bool condition)),
        PREDICATE(IsFalse,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, bool condition)),
        PREDICATE(IsNull,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, const void *ptr)),
        PREDICATE(NotNull,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, const void *ptr)),
        PREDICATE(StatusOk,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, OPSTATUS actual)),
        PREDICATE(StatusEq,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, OPSTATUS actual,
                   OPSTATUS expected)),
        PREDICATE(CmpEq,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, CMPOUT actual,
                   CMPOUT expected)),
        PREDICATE(View8Eq,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr,
                   MODULE_TYPE(Text, View8) actual,
                   MODULE_TYPE(Text, View8) expected)),
        PREDICATE(View8Contains,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr,
                   MODULE_TYPE(Text, View8) haystack,
                   MODULE_TYPE(Text, View8) needle)),
        PREDICATE(EqI64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, int64_t actual,
                   int64_t expected)),
        PREDICATE(NeI64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, int64_t actual,
                   int64_t expected)),
        PREDICATE(LtI64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, int64_t actual,
                   int64_t expected)),
        PREDICATE(LeI64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, int64_t actual,
                   int64_t expected)),
        PREDICATE(GtI64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, int64_t actual,
                   int64_t expected)),
        PREDICATE(GeI64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, int64_t actual,
                   int64_t expected)),
        PREDICATE(EqU64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, uint64_t actual,
                   uint64_t expected)),
        PREDICATE(NeU64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, uint64_t actual,
                   uint64_t expected)),
        PREDICATE(LtU64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, uint64_t actual,
                   uint64_t expected)),
        PREDICATE(LeU64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, uint64_t actual,
                   uint64_t expected)),
        PREDICATE(GtU64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, uint64_t actual,
                   uint64_t expected)),
        PREDICATE(GeU64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, uint64_t actual,
                   uint64_t expected)),
        PREDICATE(NearF64,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, double actual,
                   double expected, double epsilon)),
        PREDICATE(StrEq,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, const char *actual,
                   const char *expected)),
        PREDICATE(StrNe,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, const char *actual,
                   const char *expected)),
        PREDICATE(MemEq,
                  (MODULE_TYPE(Test, Context) *ctx, const char *file,
                   uint32_t line, const char *expr, const void *actual,
                   const void *expected, size_t size))
    )
));

#include "Impl/Assert.impl"

/* ========================================================================== */
/* Approved Public Sugar Macros (TEST_EXPECT_* / TEST_ASSERT_*)               */
/* ========================================================================== */

#define TEST_EXPECT_TRUE(ctx, cond)                                            \
  ((void)MODULE_FUNC(Test, Assert, IsTrue)((ctx), __FILE__, (uint32_t)__LINE__,\
                                           #cond, (cond)))
#define TEST_EXPECT_FALSE(ctx, cond)                                           \
  ((void)MODULE_FUNC(Test, Assert, IsFalse)((ctx), __FILE__,                   \
                                            (uint32_t)__LINE__, #cond,         \
                                            (cond)))
#define TEST_EXPECT_NULL(ctx, ptr)                                             \
  ((void)MODULE_FUNC(Test, Assert, IsNull)((ctx), __FILE__, (uint32_t)__LINE__,\
                                           #ptr, (ptr)))
#define TEST_EXPECT_NOT_NULL(ctx, ptr)                                         \
  ((void)MODULE_FUNC(Test, Assert, NotNull)((ctx), __FILE__,                   \
                                            (uint32_t)__LINE__, #ptr, (ptr)))
#define TEST_EXPECT_STATUS_OK(ctx, expr)                                       \
  ((void)MODULE_FUNC(Test, Assert, StatusOk)((ctx), __FILE__,                  \
                                             (uint32_t)__LINE__, #expr,        \
                                             (expr)))
#define TEST_EXPECT_STATUS_EQ(ctx, actual, expected)                           \
  ((void)MODULE_FUNC(Test, Assert, StatusEq)(                                  \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,           \
      (actual), (expected)))
#define TEST_EXPECT_CMP_EQ(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, CmpEq)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,           \
      (actual), (expected)))
#define TEST_EXPECT_VIEW8_EQ(ctx, actual, expected)                            \
  ((void)MODULE_FUNC(Test, Assert, View8Eq)(                                   \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,           \
      (actual), (expected)))
#define TEST_EXPECT_VIEW8_CONTAINS(ctx, haystack, needle)                      \
  ((void)MODULE_FUNC(Test, Assert, View8Contains)(                             \
      (ctx), __FILE__, (uint32_t)__LINE__, #haystack " contains " #needle,     \
      (haystack), (needle)))
#define TEST_EXPECT_EQ_I64(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, EqI64)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,           \
      (int64_t)(actual), (int64_t)(expected)))
#define TEST_EXPECT_NE_I64(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, NeI64)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " != " #expected,           \
      (int64_t)(actual), (int64_t)(expected)))
#define TEST_EXPECT_LT_I64(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, LtI64)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " < " #expected,            \
      (int64_t)(actual), (int64_t)(expected)))
#define TEST_EXPECT_LE_I64(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, LeI64)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " <= " #expected,           \
      (int64_t)(actual), (int64_t)(expected)))
#define TEST_EXPECT_GT_I64(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, GtI64)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " > " #expected,            \
      (int64_t)(actual), (int64_t)(expected)))
#define TEST_EXPECT_GE_I64(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, GeI64)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " >= " #expected,           \
      (int64_t)(actual), (int64_t)(expected)))
#define TEST_EXPECT_EQ_U64(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, EqU64)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,           \
      (uint64_t)(actual), (uint64_t)(expected)))
#define TEST_EXPECT_NE_U64(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, NeU64)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " != " #expected,           \
      (uint64_t)(actual), (uint64_t)(expected)))
#define TEST_EXPECT_LT_U64(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, LtU64)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " < " #expected,            \
      (uint64_t)(actual), (uint64_t)(expected)))
#define TEST_EXPECT_LE_U64(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, LeU64)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " <= " #expected,           \
      (uint64_t)(actual), (uint64_t)(expected)))
#define TEST_EXPECT_GT_U64(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, GtU64)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " > " #expected,            \
      (uint64_t)(actual), (uint64_t)(expected)))
#define TEST_EXPECT_GE_U64(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, GeU64)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " >= " #expected,           \
      (uint64_t)(actual), (uint64_t)(expected)))
#define TEST_EXPECT_NEAR_F64(ctx, actual, expected, eps)                       \
  ((void)MODULE_FUNC(Test, Assert, NearF64)(                                   \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " ~= " #expected,           \
      (double)(actual), (double)(expected), (double)(eps)))
#define TEST_EXPECT_STR_EQ(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, StrEq)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,           \
      (actual), (expected)))
#define TEST_EXPECT_STR_NE(ctx, actual, expected)                              \
  ((void)MODULE_FUNC(Test, Assert, StrNe)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " != " #expected,           \
      (actual), (expected)))
#define TEST_EXPECT_MEM_EQ(ctx, actual, expected, size)                        \
  ((void)MODULE_FUNC(Test, Assert, MemEq)(                                     \
      (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,           \
      (actual), (expected), (size)))

#define TEST_ASSERT_TRUE(ctx, cond)                                            \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, IsTrue)((ctx), __FILE__,                    \
                                           (uint32_t)__LINE__, #cond,          \
                                           (cond))) {                          \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_FALSE(ctx, cond)                                           \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, IsFalse)((ctx), __FILE__,                   \
                                            (uint32_t)__LINE__, #cond,         \
                                            (cond))) {                         \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_NULL(ctx, ptr)                                             \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, IsNull)((ctx), __FILE__,                    \
                                           (uint32_t)__LINE__, #ptr,           \
                                           (ptr))) {                           \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_NOT_NULL(ctx, ptr)                                         \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, NotNull)((ctx), __FILE__,                   \
                                            (uint32_t)__LINE__, #ptr,          \
                                            (ptr))) {                          \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_STATUS_OK(ctx, expr)                                       \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, StatusOk)((ctx), __FILE__,                  \
                                             (uint32_t)__LINE__, #expr,        \
                                             (expr))) {                        \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_STATUS_EQ(ctx, actual, expected)                           \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, StatusEq)(                                  \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,     \
            (actual), (expected))) {                                           \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_CMP_EQ(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, CmpEq)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,     \
            (actual), (expected))) {                                           \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_VIEW8_EQ(ctx, actual, expected)                            \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, View8Eq)(                                   \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,     \
            (actual), (expected))) {                                           \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_VIEW8_CONTAINS(ctx, haystack, needle)                      \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, View8Contains)(                             \
            (ctx), __FILE__, (uint32_t)__LINE__,                               \
            #haystack " contains " #needle, (haystack), (needle))) {           \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_EQ_I64(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, EqI64)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,     \
            (int64_t)(actual), (int64_t)(expected))) {                         \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_NE_I64(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, NeI64)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " != " #expected,     \
            (int64_t)(actual), (int64_t)(expected))) {                         \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_LT_I64(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, LtI64)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " < " #expected,      \
            (int64_t)(actual), (int64_t)(expected))) {                         \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_LE_I64(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, LeI64)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " <= " #expected,     \
            (int64_t)(actual), (int64_t)(expected))) {                         \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_GT_I64(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, GtI64)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " > " #expected,      \
            (int64_t)(actual), (int64_t)(expected))) {                         \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_GE_I64(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, GeI64)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " >= " #expected,     \
            (int64_t)(actual), (int64_t)(expected))) {                         \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_EQ_U64(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, EqU64)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,     \
            (uint64_t)(actual), (uint64_t)(expected))) {                       \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_NE_U64(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, NeU64)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " != " #expected,     \
            (uint64_t)(actual), (uint64_t)(expected))) {                       \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_LT_U64(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, LtU64)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " < " #expected,      \
            (uint64_t)(actual), (uint64_t)(expected))) {                       \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_LE_U64(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, LeU64)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " <= " #expected,     \
            (uint64_t)(actual), (uint64_t)(expected))) {                       \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_GT_U64(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, GtU64)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " > " #expected,      \
            (uint64_t)(actual), (uint64_t)(expected))) {                       \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_GE_U64(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, GeU64)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " >= " #expected,     \
            (uint64_t)(actual), (uint64_t)(expected))) {                       \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_NEAR_F64(ctx, actual, expected, eps)                       \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, NearF64)(                                   \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " ~= " #expected,     \
            (double)(actual), (double)(expected), (double)(eps))) {            \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_STR_EQ(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, StrEq)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,     \
            (actual), (expected))) {                                           \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_STR_NE(ctx, actual, expected)                              \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, StrNe)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " != " #expected,     \
            (actual), (expected))) {                                           \
      return;                                                                  \
    }                                                                          \
  } while (0)
#define TEST_ASSERT_MEM_EQ(ctx, actual, expected, size)                        \
  do {                                                                         \
    if (!MODULE_FUNC(Test, Assert, MemEq)(                                     \
            (ctx), __FILE__, (uint32_t)__LINE__, #actual " == " #expected,     \
            (actual), (expected), (size))) {                                   \
      return;                                                                  \
    }                                                                          \
  } while (0)

/* EOF */
