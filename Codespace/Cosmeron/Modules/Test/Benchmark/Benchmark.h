#pragma once

#include "../Runner/Runner.h"

/* ========================================================================== */
/* Forward Declaration & Delegate: TestBenchFn                                */
/* ========================================================================== */

FORWARD_OBJECT(Test, BenchState);

COSMERON_PROTECTED(DELEGATE_PROCEDURE(
    TestBenchFn, (MODULE_TYPE(Test, BenchState) *state)));

/* ========================================================================== */
/* Declarations: BenchOptions, BenchResult, BenchState & Benchmark            */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Test,
    STRUCT(BenchOptions,
        FIELDS(
            uint64_t warmupMs;
            uint64_t minTimeMs;
            size_t minIterations;
            size_t samples;
        )
    ),

    STRUCT(BenchResult,
        FIELDS(
            const char *name;
            size_t iterationsPerSample;
            size_t samples;
            uint64_t totalNs;
            double meanNs;
            double minNs;
            double maxNs;
            double medianNs;
            double stddevNs;
            double opsPerSec;
            double bytesPerSec;
        )
    ),

    OBJECT(BenchState,
        FIELDS(
            size_t iterations;
            uint64_t elapsedNs;
            uint64_t resumeStartNs;
            uint64_t bytesProcessed;
            uint64_t itemsProcessed;
            bool timingActive;
        ),
        PROCEDURE(PauseTiming, ()),
        PROCEDURE(ResumeTiming, ()),
        PROCEDURE(SetBytesProcessed, (uint64_t bytes)),
        PROCEDURE(SetItemsProcessed, (uint64_t items)),
        CONST_FUNCTION_INLINE(size_t, Iterations, (), {
          return self != NULL ? self->iterations : 0U;
        })
    ),

    PACKAGE(Benchmark,
        OPERATION(Run,
                  (const char *name, TDELEGATE(TestBenchFn) fn,
                   const MODULE_TYPE(Test, BenchOptions) *options,
                   MODULE_TYPE(Test, BenchResult) *outResult)),
        OPERATION(FormatResult,
                  (const MODULE_TYPE(Test, BenchResult) *result,
                   MODULE_ENUM(Test, OutputFormat) format, FILE *output)),
        PROCEDURE(DoNotOptimize, (const void *ptr))
    )
));

#include "Impl/Benchmark.impl"

/* EOF */
