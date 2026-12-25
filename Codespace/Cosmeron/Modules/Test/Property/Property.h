#pragma once

#include "../Assert/Assert.h"

/* ========================================================================== */
/* Forward Declaration & Delegate: TestPropertyFn                             */
/* ========================================================================== */

FORWARD_OBJECT(Test, Gen);

COSMERON_PROTECTED(DELEGATE_PREDICATE(
    TestPropertyFn,
    (MODULE_TYPE(Test, Context) *ctx, MODULE_TYPE(Test, Gen) *gen)));

/* ========================================================================== */
/* Declarations: Gen, PropertyOptions, PropertyResult & Property              */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Test,
    STRUCT(PropertyOptions,
        FIELDS(
            size_t trials;
            uint64_t seed;
        )
    ),

    STRUCT(PropertyResult,
        FIELDS(
            bool passed;
            uint64_t seed;
            size_t trialsRun;
            size_t failingTrial;
            MODULE_TYPE(Test, Failure) failure;
        )
    ),

    OBJECT(Gen,
        FIELDS(
            MODULE_TYPE(Random, XoshiroState) prng;
            uint64_t seed;
            uint64_t drawCount;
        ),
        PROCEDURE(Seed, (uint64_t seed)),
        FUNCTION(bool, Bool, ()),
        FUNCTION(uint64_t, U64, ()),
        FUNCTION(uint64_t, U64Range, (uint64_t minVal, uint64_t maxVal)),
        FUNCTION(int64_t, I64Range, (int64_t minVal, int64_t maxVal)),
        FUNCTION(double, F64Unit, ()),
        FUNCTION(double, F64Range, (double minVal, double maxVal)),
        FUNCTION(int64_t, EdgeI64, ()),
        FUNCTION(uint64_t, EdgeU64, ()),
        PROCEDURE(Bytes, (uint8_t *outBuf, size_t len)),
        OPERATION(AsciiString,
                  (char *outBuf, size_t capacity, size_t minLen, size_t maxLen,
                   size_t *outLen)),
        CONST_FUNCTION_INLINE(uint64_t, CurrentSeed, (), {
          return self != NULL ? self->seed : 0U;
        })
    ),

    PACKAGE(Property,
        OPERATION(Check,
                  (const char *name, TDELEGATE(TestPropertyFn) prop,
                   const MODULE_TYPE(Test, PropertyOptions) *options,
                   MODULE_TYPE(Test, PropertyResult) *outResult)),
        OPERATION(CheckInContext,
                  (MODULE_TYPE(Test, Context) *ctx, const char *name,
                   TDELEGATE(TestPropertyFn) prop,
                   const MODULE_TYPE(Test, PropertyOptions) *options)),
        FUNCTION(int64_t, ShrinkI64, (int64_t value)),
        FUNCTION(uint64_t, ShrinkU64, (uint64_t value))
    )
));

#include "Impl/Property.impl"

/* EOF */
