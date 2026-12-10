#pragma once

#include "../Transaction/Transaction.h"

/* ========================================================================== */
/* Struct & Package Declaration: Database_MagnetarTable                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    STRUCT(MagnetarTable,
        FIELDS(
            MODULE_TYPE(Database, MagnetarSchemaDesc) schema;
            uint64_t schemaHash;
            uint16_t keyFieldIndex;
            uint16_t indexCount;
            uint16_t indexFieldIndices[16];
            bool attached;
        )
    ),

    PACKAGE(MagnetarTable,
        OPERATION(Attach,
                  (MODULE_TYPE(Database, MagnetarTable) *table,
                   MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   const MODULE_TYPE(Database, MagnetarSchemaDesc) *schema)),
        OPERATION(Insert,
                  (const MODULE_TYPE(Database, MagnetarTable) *table,
                   MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   void *ioRecord)),
        OPERATION(Get,
                  (const MODULE_TYPE(Database, MagnetarTable) *table,
                   MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   const void *keyPtr, void *outRecord)),
        OPERATION(Exists,
                  (const MODULE_TYPE(Database, MagnetarTable) *table,
                   MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   const void *keyPtr, bool *outExists)),
        OPERATION(Update,
                  (const MODULE_TYPE(Database, MagnetarTable) *table,
                   MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   const void *record)),
        OPERATION(Upsert,
                  (const MODULE_TYPE(Database, MagnetarTable) *table,
                   MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   void *ioRecord)),
        OPERATION(Remove,
                  (const MODULE_TYPE(Database, MagnetarTable) *table,
                   MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   const void *keyPtr)),
        OPERATION(Count,
                  (const MODULE_TYPE(Database, MagnetarTable) *table,
                   MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   uint64_t *outCount)),
        OPERATION(GetByUnique,
                  (const MODULE_TYPE(Database, MagnetarTable) *table,
                   MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   uint16_t fieldIndex, const void *fieldValuePtr,
                   void *outRecord)),
        OPERATION(Drop,
                  (MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   const char *tableName)),
        OPERATION(ListTables,
                  (MODULE_TYPE(Database, MagnetarTransaction) *tx,
                   char *outNames, size_t maxTables, size_t nameCapacity,
                   size_t *outCount))
    )
));

#include "Impl/Table.impl"

/* EOF */
