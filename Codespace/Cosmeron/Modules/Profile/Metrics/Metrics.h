#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* MetricKind X-Macro Table (Row-Tuple Pattern)                               */
/* ========================================================================== */

#define PROFILE_METRIC_KIND_COL_NAME(NAME, VALUE) NAME
#define PROFILE_METRIC_KIND_COL_VALUE(NAME, VALUE) VALUE
#define PROFILE_METRIC_KIND_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(PROFILE_METRIC_KIND_COL_, FIELD) ROW

#define PROFILE_METRIC_KIND_TABLE(X)                                           \
  X((COUNTER, 0))                                                              \
  X((GAUGE, 1))                                                                \
  X((HISTOGRAM, 2))

/* ========================================================================== */
/* Declarative Types & Objects: Counter, Gauge, Histogram, Registry           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Profile,
    ENUM_EX(MetricKind, PROFILE_METRIC_KIND_TABLE, QUALIFIED),

    STRUCT(HistogramSnapshot,
        FIELDS(
            uint64_t count;
            double sum;
            double min;
            double max;
            uint64_t bucketCounts[MODULE_CONST(Profile, Internal, MAX_BUCKETS)];
            double bucketBounds[MODULE_CONST(Profile, Internal, MAX_BUCKETS)];
            size_t bucketCount;
        )
    ),

    OBJECT(Counter,
        FIELDS(
            const char *name;
            uint64_t value;
            MODULE_ITYPE(Profile, Lock) lock;
        ),
        OPERATION(Create, (const char *name)),
        PROCEDURE(Destroy, ()),
        PROCEDURE(Increment, ()),
        PROCEDURE(Add, (uint64_t delta)),
        PROCEDURE(Reset, ()),
        CONST_FUNCTION(uint64_t, Value, ())
    ),

    OBJECT(Gauge,
        FIELDS(
            const char *name;
            int64_t value;
            MODULE_ITYPE(Profile, Lock) lock;
        ),
        OPERATION(Create, (const char *name)),
        PROCEDURE(Destroy, ()),
        PROCEDURE(Set, (int64_t value)),
        PROCEDURE(Increment, ()),
        PROCEDURE(Decrement, ()),
        PROCEDURE(Add, (int64_t delta)),
        CONST_FUNCTION(int64_t, Value, ())
    ),

    OBJECT(Histogram,
        FIELDS(
            const char *name;
            uint64_t count;
            double sum;
            double min;
            double max;
            uint64_t bucketCounts[MODULE_CONST(Profile, Internal, MAX_BUCKETS)];
            double bucketBounds[MODULE_CONST(Profile, Internal, MAX_BUCKETS)];
            size_t bucketCount;
            MODULE_ITYPE(Profile, Lock) lock;
        ),
        OPERATION(Create,
                  (const char *name, const double *bounds, size_t boundCount)),
        PROCEDURE(Destroy, ()),
        PROCEDURE(Observe, (double value)),
        PROCEDURE(Reset, ()),
        CONST_OPERATION(Snapshot,
                        (MODULE_TYPE(Profile, HistogramSnapshot) *outSnap)),
        CONST_OPERATION(Quantile, (double q, double *outValue))
    ),

    ISTRUCT(RegistryEntry,
        FIELDS(
            MODULE_ENUM(Profile, MetricKind) kind;
            void *metric;
        )
    ),

    OBJECT(Registry,
        FIELDS(
            MODULE_ITYPE(Profile, RegistryEntry) *entries;
            size_t count;
            size_t capacity;
            MODULE_ITYPE(Profile, Lock) lock;
        ),
        OPERATION(Create, (size_t initialCapacity)),
        PROCEDURE(Destroy, ()),
        OPERATION(RegisterCounter, (MODULE_TYPE(Profile, Counter) *counter)),
        OPERATION(RegisterGauge, (MODULE_TYPE(Profile, Gauge) *gauge)),
        OPERATION(RegisterHistogram,
                  (MODULE_TYPE(Profile, Histogram) *histogram)),
        CONST_OPERATION(ExportJson,
                        (char *dst, size_t capacity, size_t *outWritten))
    )
));

#include "Impl/Metrics.impl"

/* EOF */
