#pragma once

#include "../BTree/BTree.h"
#include "../Blob/Blob.h"

/* ========================================================================== */
/* Structs & Package Declaration: Database_MagnetarSchema                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    STRUCT(MagnetarFieldDesc,
        FIELDS(
            const char *name;
            uint16_t fieldType;
            uint16_t flags;
            uint32_t offset;
            uint32_t size;
        )
    ),

    STRUCT(MagnetarSchemaDesc,
        FIELDS(
            const char *tableName;
            uint32_t version;
            uint32_t structSize;
            const MODULE_TYPE(Database, MagnetarFieldDesc) *fields;
            uint16_t fieldCount;
        )
    ),

    STRUCT(MagnetarTableCatalogEntry,
        FIELDS(
            uint32_t schemaVersion;
            uint64_t schemaHash;
            uint64_t dataRootPage;
            uint64_t nextAutoId;
            uint64_t rowCount;
            uint16_t fieldCount;
            uint16_t indexCount;
            uint16_t indexFieldIndices[16];
            uint64_t indexRootPages[16];
        )
    ),

    PACKAGE(MagnetarSchema,
        OPERATION(Validate,
                  (const MODULE_TYPE(Database, MagnetarSchemaDesc) *schema,
                   uint16_t *outKeyFieldIndex, uint16_t *outIndexCount)),
        FUNCTION(uint64_t, ComputeHash,
                 (const MODULE_TYPE(Database, MagnetarSchemaDesc) *schema)),
        FUNCTION(size_t, RecordSize,
                 (const MODULE_TYPE(Database, MagnetarSchemaDesc) *schema)),
        OPERATION(EncodeRecord,
                  (const MODULE_TYPE(Database, MagnetarSchemaDesc) *schema,
                   const void *structPtr, void *outBuffer, size_t capacity,
                   size_t *outLength)),
        OPERATION(DecodeRecord,
                  (const MODULE_TYPE(Database, MagnetarSchemaDesc) *schema,
                   const void *buffer, size_t length, void *outStructPtr)),
        OPERATION(EncodeOrderKey,
                  (MODULE_ENUM(Database, MagnetarFieldType) fieldType,
                   const void *fieldPtr, size_t fieldSize, void *outBuffer,
                   size_t capacity, size_t *outLength)),
        OPERATION(EncodePrimaryKey,
                  (const MODULE_TYPE(Database, MagnetarSchemaDesc) *schema,
                   uint16_t keyFieldIndex, const void *structPtr,
                   void *outBuffer, size_t capacity, size_t *outLength)),
        OPERATION(CatalogEncodeEntry,
                  (const MODULE_TYPE(Database, MagnetarTableCatalogEntry)
                       *entry,
                   void *outBuffer, size_t capacity, size_t *outLength)),
        OPERATION(CatalogDecodeEntry,
                  (const void *buffer, size_t length,
                   MODULE_TYPE(Database, MagnetarTableCatalogEntry) *outEntry)),
        OPERATION(CatalogGet,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t catalogRootPage, const char *tableName,
                   MODULE_TYPE(Database, MagnetarTableCatalogEntry) *outEntry)),
        OPERATION(CatalogPut,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t *ioCatalogRootPage, const char *tableName,
                   const MODULE_TYPE(Database, MagnetarTableCatalogEntry)
                       *entry)),
        OPERATION(CatalogRemove,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t *ioCatalogRootPage, const char *tableName))
    )
));

#include "Impl/Schema.impl"

/* EOF */
