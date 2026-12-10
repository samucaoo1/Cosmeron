#pragma once

#include "../Table/Table.h"

/* ========================================================================== */
/* Structs & Package Declaration: Database_MagnetarQuery                      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    STRUCT(MagnetarQueryFilter,
        FIELDS(
            uint16_t fieldIndex;
            uint16_t op;
            unsigned char lowKey[256];
            uint16_t lowLen;
            unsigned char highKey[256];
            uint16_t highLen;
        )
    ),

    STRUCT(MagnetarQuery,
        FIELDS(
            const MODULE_TYPE(Database, MagnetarTable) *table;
            MODULE_TYPE(Database, MagnetarTransaction) *tx;
            OPSTATUS status;
            MODULE_TYPE(Database, MagnetarQueryFilter) filters[8];
            uint16_t filterCount;
            bool (*predicate)(const void *record, void *context);
            void *predicateContext;
            bool hasSort;
            uint16_t sortFieldIndex;
            MODULE_ENUM(Database, MagnetarSortOrder) sortOrder;
            bool hasLimit;
            size_t limit;
            size_t skip;
        )
    ),

    PACKAGE(MagnetarQuery,
        PROCEDURE_INLINE(
            Init,
            (MODULE_TYPE(Database, MagnetarQuery) *query,
             const MODULE_TYPE(Database, MagnetarTable) *table,
             MODULE_TYPE(Database, MagnetarTransaction) *tx), {
              if (query == NULL) {
                return;
              }
              memset(query, 0, sizeof(*query));
              query->table = table;
              query->tx = tx;
              if (table == NULL || !table->attached ||
                  !MODULE_FUNC(Database, MagnetarTransaction, IsActive)(tx)) {
                query->status = STATUS_CONST(INVALID_ARGUMENT);
              } else {
                query->status = STATUS_CONST(SUCCESS);
              }
            }),

        FUNCTION(MODULE_TYPE(Database, MagnetarQuery) *, FilterEq,
                 (MODULE_TYPE(Database, MagnetarQuery) *query,
                  uint16_t fieldIndex, const void *valuePtr)),
        FUNCTION(MODULE_TYPE(Database, MagnetarQuery) *, FilterNeq,
                 (MODULE_TYPE(Database, MagnetarQuery) *query,
                  uint16_t fieldIndex, const void *valuePtr)),
        FUNCTION(MODULE_TYPE(Database, MagnetarQuery) *, FilterGt,
                 (MODULE_TYPE(Database, MagnetarQuery) *query,
                  uint16_t fieldIndex, const void *valuePtr)),
        FUNCTION(MODULE_TYPE(Database, MagnetarQuery) *, FilterGte,
                 (MODULE_TYPE(Database, MagnetarQuery) *query,
                  uint16_t fieldIndex, const void *valuePtr)),
        FUNCTION(MODULE_TYPE(Database, MagnetarQuery) *, FilterLt,
                 (MODULE_TYPE(Database, MagnetarQuery) *query,
                  uint16_t fieldIndex, const void *valuePtr)),
        FUNCTION(MODULE_TYPE(Database, MagnetarQuery) *, FilterLte,
                 (MODULE_TYPE(Database, MagnetarQuery) *query,
                  uint16_t fieldIndex, const void *valuePtr)),
        FUNCTION(MODULE_TYPE(Database, MagnetarQuery) *, FilterRange,
                 (MODULE_TYPE(Database, MagnetarQuery) *query,
                  uint16_t fieldIndex, const void *minPtr,
                  const void *maxPtr)),
        FUNCTION(MODULE_TYPE(Database, MagnetarQuery) *, FilterPrefix,
                 (MODULE_TYPE(Database, MagnetarQuery) *query,
                  uint16_t fieldIndex, const char *prefix)),
        FUNCTION(MODULE_TYPE(Database, MagnetarQuery) *, FilterBy,
                 (MODULE_TYPE(Database, MagnetarQuery) *query,
                  bool (*predicate)(const void *record, void *context),
                  void *context)),
        FUNCTION(MODULE_TYPE(Database, MagnetarQuery) *, SortBy,
                 (MODULE_TYPE(Database, MagnetarQuery) *query,
                  uint16_t fieldIndex,
                  MODULE_ENUM(Database, MagnetarSortOrder) order)),
        FUNCTION(MODULE_TYPE(Database, MagnetarQuery) *, Limit,
                 (MODULE_TYPE(Database, MagnetarQuery) *query, size_t limit)),
        FUNCTION(MODULE_TYPE(Database, MagnetarQuery) *, Skip,
                 (MODULE_TYPE(Database, MagnetarQuery) *query, size_t skip)),

        OPERATION(First,
                  (MODULE_TYPE(Database, MagnetarQuery) *query,
                   void *outRecord)),
        OPERATION(Collect,
                  (MODULE_TYPE(Database, MagnetarQuery) *query,
                   void *outRecords, size_t maxRecords, size_t *outCount)),
        OPERATION(ForEach,
                  (MODULE_TYPE(Database, MagnetarQuery) *query,
                   OPSTATUS (*visitor)(const void *record, void *context,
                                       bool *outContinue),
                   void *context)),
        OPERATION(Count,
                  (MODULE_TYPE(Database, MagnetarQuery) *query,
                   uint64_t *outCount)),
        OPERATION(Exists,
                  (MODULE_TYPE(Database, MagnetarQuery) *query,
                   bool *outExists)),
        OPERATION(RemoveMatching,
                  (MODULE_TYPE(Database, MagnetarQuery) *query,
                   uint64_t *outRemovedCount))
    )
));

#include "Impl/Query.impl"

/* EOF */
