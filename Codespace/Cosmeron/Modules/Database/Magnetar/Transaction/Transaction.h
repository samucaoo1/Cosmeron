#pragma once

#include "../Engine/Engine.h"

/* ========================================================================== */
/* Struct & Package Declaration: Database_MagnetarTransaction                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    STRUCT(MagnetarTransaction,
        FIELDS(
            MODULE_TYPE(Database, MagnetarEngine) *engine;
            MODULE_ENUM(Database, MagnetarTxMode) mode;
            uint64_t txId;
            uint64_t catalogRootPage;
            bool active;
        )
    ),

    PACKAGE(MagnetarTransaction,
        PREDICATE_INLINE(
            IsActive, (const MODULE_TYPE(Database, MagnetarTransaction) *tx), {
              return tx != NULL && tx->active && tx->engine != NULL;
            }),

        PREDICATE_INLINE(
            IsWritable, (const MODULE_TYPE(Database, MagnetarTransaction) *tx),
            {
              return tx != NULL && tx->active && tx->engine != NULL &&
                     tx->mode ==
                         MODULE_CONST(Database, MagnetarTxMode, READ_WRITE);
            }),

        OPERATION(Begin,
                  (MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   MODULE_TYPE(Database, MagnetarEngine) *engine,
                   MODULE_ENUM(Database, MagnetarTxMode) mode)),
        OPERATION(Commit, (MODULE_TYPE(Database, MagnetarTransaction) *tx)),
        OPERATION(Rollback, (MODULE_TYPE(Database, MagnetarTransaction) *tx)),
        OPERATION(WriteBlob,
                  (MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   const void *data, size_t length,
                   MODULE_TYPE(Database, MagnetarBlobRef) *outRef)),
        OPERATION(ReadBlob,
                  (MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   MODULE_TYPE(Database, MagnetarBlobRef) ref,
                   void *outBuffer, size_t capacity, size_t *outLength)),
        OPERATION(FreeBlob,
                  (MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   MODULE_TYPE(Database, MagnetarBlobRef) ref)),
        OPERATION(WriteText,
                  (MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   const char *utf8,
                   MODULE_TYPE(Database, MagnetarTextRef) *outRef)),
        OPERATION(ReadText,
                  (MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   MODULE_TYPE(Database, MagnetarTextRef) ref,
                   char *outBuffer, size_t capacity, size_t *outLength)),
        OPERATION(FreeText,
                  (MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   MODULE_TYPE(Database, MagnetarTextRef) ref))
    )
));

#include "Impl/Transaction.impl"

/* EOF */
