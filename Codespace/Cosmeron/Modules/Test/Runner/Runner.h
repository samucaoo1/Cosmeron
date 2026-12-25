#pragma once

#include "../Assert/Assert.h"

/* ========================================================================== */
/* OutputFormat X-Macro Table                                                 */
/* ========================================================================== */

#define TEST_OUTPUT_FORMAT_COL_NAME(NAME, VALUE) NAME
#define TEST_OUTPUT_FORMAT_COL_VALUE(NAME, VALUE) VALUE
#define TEST_OUTPUT_FORMAT_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(TEST_OUTPUT_FORMAT_COL_, FIELD) ROW

#define TEST_OUTPUT_FORMAT_TABLE(X)                                            \
  X((PRETTY, 0))                                                               \
  X((PLAIN, 1))                                                                \
  X((TAP, 2))                                                                  \
  X((JSON, 3))

/* ========================================================================== */
/* Delegates: TestCaseFn & TestHookFn                                         */
/* ========================================================================== */

COSMERON_PROTECTED(DELEGATE_PROCEDURE(
    TestCaseFn, (MODULE_TYPE(Test, Context) *ctx)));

COSMERON_PROTECTED(DELEGATE_PROCEDURE(TestHookFn, ()));

/* ========================================================================== */
/* Declarations: OutputFormat, CaseDesc, RunnerOptions, Suite & Runner        */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Test,
    ENUM_EX(OutputFormat, TEST_OUTPUT_FORMAT_TABLE, QUALIFIED),

    STRUCT(CaseDesc,
        FIELDS(
            const char *suite;
            const char *name;
            TDELEGATE(TestCaseFn) fn;
            TDELEGATE(TestHookFn) beforeEach;
            TDELEGATE(TestHookFn) afterEach;
            bool skipped;
            const char *skipReason;
        )
    ),

    STRUCT(RunnerOptions,
        FIELDS(
            MODULE_ENUM(Test, OutputFormat) format;
            const char *filter;
            bool failFast;
            bool useColor;
            bool quiet;
            bool listOnly;
            FILE *output;
        )
    ),

    STRUCT(RunSummary,
        FIELDS(
            size_t total;
            size_t passed;
            size_t failed;
            size_t skipped;
            size_t assertions;
            uint64_t totalDurationNs;
        )
    ),

    OBJECT(Suite,
        FIELDS(
            const char *name;
            TDELEGATE(TestHookFn) beforeEach;
            TDELEGATE(TestHookFn) afterEach;
            MODULE_TYPE(Test, CaseDesc) *cases;
            size_t count;
            size_t capacity;
        ),
        OPERATION(Create, (const char *name)),
        PROCEDURE(SetBeforeEach, (TDELEGATE(TestHookFn) hook)),
        PROCEDURE(SetAfterEach, (TDELEGATE(TestHookFn) hook)),
        OPERATION(AddCase, (const char *name, TDELEGATE(TestCaseFn) fn)),
        OPERATION(AddSkippedCase,
                  (const char *name, TDELEGATE(TestCaseFn) fn,
                   const char *reason)),
        CONST_FUNCTION_INLINE(size_t, Count, (), {
          return self != NULL ? self->count : 0U;
        }),
        PROCEDURE(Destroy, ())
    ),

    OBJECT(Runner,
        FIELDS(
            MODULE_TYPE(Test, CaseDesc) *cases;
            size_t count;
            size_t capacity;
        ),
        OPERATION(Create, ()),
        OPERATION(AddCase, (const MODULE_TYPE(Test, CaseDesc) *desc)),
        OPERATION(AddSuite, (const MODULE_TYPE(Test, Suite) *suite)),
        OPERATION(Run,
                  (const MODULE_TYPE(Test, RunnerOptions) *options,
                   MODULE_TYPE(Test, RunSummary) *outSummary)),
        OPERATION(ParseArgs,
                  (int argc, const char *const *argv,
                   MODULE_TYPE(Test, RunnerOptions) *outOptions)),
        CONST_FUNCTION_INLINE(size_t, Count, (), {
          return self != NULL ? self->count : 0U;
        }),
        PROCEDURE(Destroy, ())
    )
));

#include "Impl/Runner.impl"

/* EOF */
