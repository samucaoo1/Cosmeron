#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: Database_SqlValue                                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    PACKAGE(SqlValue,
        FUNCTION_INLINE(MODULE_TYPE(Database, SqlValue), Null, (void), {
          MODULE_TYPE(Database, SqlValue) v;
          memset(&v, 0, sizeof(v));
          v.type = MODULE_CONST(Database, SqlValueType, NULL_VAL);
          return v;
        }),

        FUNCTION_INLINE(MODULE_TYPE(Database, SqlValue), Int, (int64_t val), {
          MODULE_TYPE(Database, SqlValue) v;
          memset(&v, 0, sizeof(v));
          v.type = MODULE_CONST(Database, SqlValueType, INTEGER);
          v.intVal = val;
          return v;
        }),

        FUNCTION_INLINE(MODULE_TYPE(Database, SqlValue), Real, (double val), {
          MODULE_TYPE(Database, SqlValue) v;
          memset(&v, 0, sizeof(v));
          if (MODULE_IFUNC(Database, SqlCommon, IsNaN)(val)) {
            v.type = MODULE_CONST(Database, SqlValueType, NULL_VAL);
          } else {
            v.type = MODULE_CONST(Database, SqlValueType, REAL);
            v.realVal = val == 0.0 ? 0.0 : val;
          }
          return v;
        }),

        OPERATION(MakeText,
                  (const MODULE_TYPE(Memory, Allocator) *allocator,
                   const char *str, size_t len,
                   MODULE_TYPE(Database, SqlValue) *outVal)),
        OPERATION(MakeBlob,
                  (const MODULE_TYPE(Memory, Allocator) *allocator,
                   const void *data, size_t len,
                   MODULE_TYPE(Database, SqlValue) *outVal)),
        OPERATION(Clone,
                  (const MODULE_TYPE(Memory, Allocator) *allocator,
                   const MODULE_TYPE(Database, SqlValue) *src,
                   MODULE_TYPE(Database, SqlValue) *outVal)),
        PROCEDURE(Free,
                  (const MODULE_TYPE(Memory, Allocator) *allocator,
                   MODULE_TYPE(Database, SqlValue) *val)),

        COMPARISON(Compare,
                   (const MODULE_TYPE(Database, SqlValue) *left,
                    const MODULE_TYPE(Database, SqlValue) *right)),
        PREDICATE(IsTruthy, (const MODULE_TYPE(Database, SqlValue) *val)),
        FUNCTION(int64_t, ToInt, (const MODULE_TYPE(Database, SqlValue) *val)),
        FUNCTION(double, ToReal, (const MODULE_TYPE(Database, SqlValue) *val)),
        OPERATION(ToText,
                  (const MODULE_TYPE(Memory, Allocator) *allocator,
                   const MODULE_TYPE(Database, SqlValue) *val,
                   MODULE_TYPE(Database, SqlValue) *outVal)),
        OPERATION(ApplyAffinity,
                  (const MODULE_TYPE(Memory, Allocator) *allocator,
                   MODULE_ENUM(Database, SqlAffinity) affinity,
                   MODULE_TYPE(Database, SqlValue) *ioVal)),
        OPERATION(Cast,
                  (const MODULE_TYPE(Memory, Allocator) *allocator,
                   const MODULE_TYPE(Database, SqlValue) *src,
                   MODULE_ENUM(Database, SqlAffinity) target,
                   MODULE_TYPE(Database, SqlValue) *outVal)),

        PROCEDURE(EncodeRowId, (int64_t rowId, unsigned char outKey[8])),
        FUNCTION(int64_t, DecodeRowId, (const unsigned char key[8])),

        OPERATION(EncodeKeyPart,
                  (const MODULE_TYPE(Database, SqlValue) *val, bool desc,
                   MODULE_ITYPE(Database, SqlByteBuf) *outBuf)),

        OPERATION(EncodeRow,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   const MODULE_TYPE(Memory, Allocator) *allocator,
                   const MODULE_TYPE(Database, SqlValue) *values,
                   size_t count,
                   MODULE_ITYPE(Database, SqlByteBuf) *outBuf)),
        OPERATION(DecodeRow,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   const MODULE_TYPE(Memory, Allocator) *allocator,
                   const unsigned char *data, size_t len,
                   MODULE_TYPE(Database, SqlValue) *outValues,
                   size_t maxCols, size_t *outCount)),
        OPERATION(FreeRowBlobs,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   const unsigned char *data, size_t len))
    )
));

#include "Impl/Value.impl"

/* EOF */
