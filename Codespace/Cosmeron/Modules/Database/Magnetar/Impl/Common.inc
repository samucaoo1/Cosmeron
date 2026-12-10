#pragma once

#include "../../../../Core/Condition/Status.h"
#include "../../../../Core/Memory/Allocator.h"
#include "../../../../Core/Module/Module.h"
#include "../../../Compression/Codec/Codec.h"
#include "../../../File/Stream/Stream.h"
#include "../../../Security/Checksum/CRC32C.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(DATABASE_DISABLE_FUNCTION_TABLE) &&                                \
    !defined(COSMERON_DISABLE_FT_Database)
#define COSMERON_DISABLE_FT_Database 1
#endif
#if defined(DATABASE_MAGNETAR_PAGER_DISABLE_FUNCTION_TABLE) &&                 \
    !defined(COSMERON_DISABLE_FT_Database_MagnetarPager)
#define COSMERON_DISABLE_FT_Database_MagnetarPager 1
#endif
#if defined(DATABASE_MAGNETAR_BTREE_DISABLE_FUNCTION_TABLE) &&                 \
    !defined(COSMERON_DISABLE_FT_Database_MagnetarBTree)
#define COSMERON_DISABLE_FT_Database_MagnetarBTree 1
#endif
#if defined(DATABASE_MAGNETAR_CURSOR_DISABLE_FUNCTION_TABLE) &&                \
    !defined(COSMERON_DISABLE_FT_Database_MagnetarCursor)
#define COSMERON_DISABLE_FT_Database_MagnetarCursor 1
#endif
#if defined(DATABASE_MAGNETAR_BLOB_DISABLE_FUNCTION_TABLE) &&                  \
    !defined(COSMERON_DISABLE_FT_Database_MagnetarBlob)
#define COSMERON_DISABLE_FT_Database_MagnetarBlob 1
#endif
#if defined(DATABASE_MAGNETAR_SCHEMA_DISABLE_FUNCTION_TABLE) &&                \
    !defined(COSMERON_DISABLE_FT_Database_MagnetarSchema)
#define COSMERON_DISABLE_FT_Database_MagnetarSchema 1
#endif
#if defined(DATABASE_MAGNETAR_ENGINE_DISABLE_FUNCTION_TABLE) &&                \
    !defined(COSMERON_DISABLE_FT_Database_MagnetarEngine)
#define COSMERON_DISABLE_FT_Database_MagnetarEngine 1
#endif
#if defined(DATABASE_MAGNETAR_TRANSACTION_DISABLE_FUNCTION_TABLE) &&           \
    !defined(COSMERON_DISABLE_FT_Database_MagnetarTransaction)
#define COSMERON_DISABLE_FT_Database_MagnetarTransaction 1
#endif
#if defined(DATABASE_MAGNETAR_TABLE_DISABLE_FUNCTION_TABLE) &&                 \
    !defined(COSMERON_DISABLE_FT_Database_MagnetarTable)
#define COSMERON_DISABLE_FT_Database_MagnetarTable 1
#endif
#if defined(DATABASE_MAGNETAR_QUERY_DISABLE_FUNCTION_TABLE) &&                 \
    !defined(COSMERON_DISABLE_FT_Database_MagnetarQuery)
#define COSMERON_DISABLE_FT_Database_MagnetarQuery 1
#endif

/* ========================================================================== */
/* Decoupled X-Macro Tables                                                   */
/* ========================================================================== */

#define DATABASE_MAGNETAR_OPEN_FLAG_COL_NAME(NAME, VALUE) NAME
#define DATABASE_MAGNETAR_OPEN_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_MAGNETAR_OPEN_FLAG_GET(FIELD, ROW)                            \
  PP_OP_CAT2(DATABASE_MAGNETAR_OPEN_FLAG_COL_, FIELD) ROW

#define DATABASE_MAGNETAR_OPEN_FLAG_TABLE(X)                                   \
  X((READ_ONLY, (1U << 0)))                                                    \
  X((READ_WRITE, (1U << 1)))                                                   \
  X((CREATE, (1U << 2)))                                                       \
  X((TRUNCATE, (1U << 3)))                                                     \
  X((NO_SYNC, (1U << 4)))                                                      \
  X((NO_LOCK, (1U << 5)))

#define DATABASE_MAGNETAR_PAGE_KIND_COL_NAME(NAME, VALUE) NAME
#define DATABASE_MAGNETAR_PAGE_KIND_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_MAGNETAR_PAGE_KIND_GET(FIELD, ROW)                            \
  PP_OP_CAT2(DATABASE_MAGNETAR_PAGE_KIND_COL_, FIELD) ROW

#define DATABASE_MAGNETAR_PAGE_KIND_TABLE(X)                                   \
  X((FREE, 0))                                                                 \
  X((META, 1))                                                                 \
  X((CATALOG, 2))                                                              \
  X((BTREE_INTERNAL, 3))                                                       \
  X((BTREE_LEAF, 4))                                                           \
  X((INDEX_INTERNAL, 5))                                                       \
  X((INDEX_LEAF, 6))                                                           \
  X((BLOB_DATA, 7))                                                            \
  X((FREELIST, 8))

#define DATABASE_MAGNETAR_PAGE_FLAG_COL_NAME(NAME, VALUE) NAME
#define DATABASE_MAGNETAR_PAGE_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_MAGNETAR_PAGE_FLAG_GET(FIELD, ROW)                            \
  PP_OP_CAT2(DATABASE_MAGNETAR_PAGE_FLAG_COL_, FIELD) ROW

#define DATABASE_MAGNETAR_PAGE_FLAG_TABLE(X)                                   \
  X((NONE, 0))                                                                 \
  X((COMPRESSED, (1U << 0)))

#define DATABASE_MAGNETAR_TX_MODE_COL_NAME(NAME, VALUE) NAME
#define DATABASE_MAGNETAR_TX_MODE_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_MAGNETAR_TX_MODE_GET(FIELD, ROW)                              \
  PP_OP_CAT2(DATABASE_MAGNETAR_TX_MODE_COL_, FIELD) ROW

#define DATABASE_MAGNETAR_TX_MODE_TABLE(X)                                     \
  X((READ_ONLY, 0))                                                            \
  X((READ_WRITE, 1))

#define DATABASE_MAGNETAR_FIELD_TYPE_COL_NAME(NAME, VALUE) NAME
#define DATABASE_MAGNETAR_FIELD_TYPE_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_MAGNETAR_FIELD_TYPE_GET(FIELD, ROW)                           \
  PP_OP_CAT2(DATABASE_MAGNETAR_FIELD_TYPE_COL_, FIELD) ROW

#define DATABASE_MAGNETAR_FIELD_TYPE_TABLE(X)                                  \
  X((BOOL, 1))                                                                 \
  X((I8, 2))                                                                   \
  X((U8, 3))                                                                   \
  X((I16, 4))                                                                  \
  X((U16, 5))                                                                  \
  X((I32, 6))                                                                  \
  X((U32, 7))                                                                  \
  X((I64, 8))                                                                  \
  X((U64, 9))                                                                  \
  X((F32, 10))                                                                 \
  X((F64, 11))                                                                 \
  X((FIXED_TEXT, 12))                                                          \
  X((FIXED_BYTES, 13))                                                         \
  X((TEXT_REF, 14))                                                            \
  X((BLOB_REF, 15))

#define DATABASE_MAGNETAR_FIELD_FLAG_COL_NAME(NAME, VALUE) NAME
#define DATABASE_MAGNETAR_FIELD_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_MAGNETAR_FIELD_FLAG_GET(FIELD, ROW)                           \
  PP_OP_CAT2(DATABASE_MAGNETAR_FIELD_FLAG_COL_, FIELD) ROW

#define DATABASE_MAGNETAR_FIELD_FLAG_TABLE(X)                                  \
  X((PLAIN, 0))                                                                \
  X((KEY, (1U << 0)))                                                          \
  X((AUTO_ID, (1U << 1)))                                                      \
  X((INDEX, (1U << 2)))                                                        \
  X((UNIQUE, (1U << 3)))

#define DATABASE_MAGNETAR_QUERY_OP_COL_NAME(NAME, VALUE) NAME
#define DATABASE_MAGNETAR_QUERY_OP_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_MAGNETAR_QUERY_OP_GET(FIELD, ROW)                             \
  PP_OP_CAT2(DATABASE_MAGNETAR_QUERY_OP_COL_, FIELD) ROW

#define DATABASE_MAGNETAR_QUERY_OP_TABLE(X)                                    \
  X((EQ, 0))                                                                   \
  X((NEQ, 1))                                                                  \
  X((GT, 2))                                                                   \
  X((GTE, 3))                                                                  \
  X((LT, 4))                                                                   \
  X((LTE, 5))                                                                  \
  X((RANGE, 6))                                                                \
  X((PREFIX, 7))

#define DATABASE_MAGNETAR_SORT_ORDER_COL_NAME(NAME, VALUE) NAME
#define DATABASE_MAGNETAR_SORT_ORDER_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_MAGNETAR_SORT_ORDER_GET(FIELD, ROW)                           \
  PP_OP_CAT2(DATABASE_MAGNETAR_SORT_ORDER_COL_, FIELD) ROW

#define DATABASE_MAGNETAR_SORT_ORDER_TABLE(X)                                  \
  X((ASC, 0))                                                                  \
  X((DESC, 1))

#define DATABASE_MAGNETAR_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define DATABASE_MAGNETAR_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define DATABASE_MAGNETAR_INTERNAL_CONST_GET(FIELD, ROW)                       \
  PP_OP_CAT2(DATABASE_MAGNETAR_INTERNAL_CONST_COL_, FIELD) ROW

#define DATABASE_MAGNETAR_INTERNAL_CONST_TABLE(X)                              \
  X((PAGE_SIZE, 4096))                                                         \
  X((PAGE_HEADER_SIZE, 32))                                                    \
  X((PAGE_PAYLOAD_SIZE, 4064))                                                 \
  X((PAGE_CRC_OFFSET, 28))                                                     \
  X((META_PAGE_A_ID, 0))                                                       \
  X((META_PAGE_B_ID, 1))                                                       \
  X((FIRST_DATA_PAGE_ID, 2))                                                   \
  X((NONE_PAGE_ID, 0))                                                         \
  X((FORMAT_VERSION, 1))                                                       \
  X((MAGIC_0, 0x4D))                                                           \
  X((MAGIC_1, 0x47))                                                           \
  X((MAGIC_2, 0x54))                                                           \
  X((MAGIC_3, 0x52))                                                           \
  X((DEFAULT_CACHE_CAPACITY, 64))                                              \
  X((DEFAULT_LIST_CAPACITY, 32))                                               \
  X((FREELIST_HEADER_SIZE, 8))                                                 \
  X((FREELIST_MAX_ENTRIES_PER_PAGE, 507))                                      \
  X((BTREE_NODE_HEADER_SIZE, 8))                                               \
  X((BTREE_SLOT_SIZE, 2))                                                      \
  X((BTREE_LEAF_CELL_HEADER_SIZE, 4))                                          \
  X((BTREE_INTERNAL_CELL_HEADER_SIZE, 10))                                     \
  X((BTREE_MAX_KEY_SIZE, 512))                                                 \
  X((BTREE_MAX_VALUE_SIZE, 1900))                                              \
  X((BTREE_MAX_DEPTH, 16))                                                     \
  X((BLOB_HEADER_SIZE, 8))                                                     \
  X((BLOB_MAX_CHUNK_SIZE, 4056))                                               \
  X((BLOB_COMPRESS_MIN_SIZE, 256))                                               \
  X((SCHEMA_MAX_TABLE_NAME, 64))                                               \
  X((SCHEMA_MAX_INDEXES, 16))                                                  \
  X((SCHEMA_REF_ENCODED_SIZE, 16))                                             \
  X((QUERY_MAX_FILTERS, 8))                                                    \
  X((QUERY_MAX_FILTER_KEY_SIZE, 256))

/* ========================================================================== */
/* Shared Enums, POD Structs, and Internal Infrastructure                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    ENUM_EX(MagnetarOpenFlag, DATABASE_MAGNETAR_OPEN_FLAG_TABLE, QUALIFIED),
    ENUM_EX(MagnetarPageKind, DATABASE_MAGNETAR_PAGE_KIND_TABLE, QUALIFIED),
    ENUM_EX(MagnetarPageFlag, DATABASE_MAGNETAR_PAGE_FLAG_TABLE, QUALIFIED),
    ENUM_EX(MagnetarTxMode, DATABASE_MAGNETAR_TX_MODE_TABLE, QUALIFIED),
    ENUM_EX(MagnetarFieldType, DATABASE_MAGNETAR_FIELD_TYPE_TABLE, QUALIFIED),
    ENUM_EX(MagnetarFieldFlag, DATABASE_MAGNETAR_FIELD_FLAG_TABLE, QUALIFIED),
    ENUM_EX(MagnetarQueryOp, DATABASE_MAGNETAR_QUERY_OP_TABLE, QUALIFIED),
    ENUM_EX(MagnetarSortOrder, DATABASE_MAGNETAR_SORT_ORDER_TABLE, QUALIFIED),

    STRUCT(MagnetarBlobRef,
        FIELDS(
            uint64_t pageId;
            uint32_t length;
            uint32_t crc32c;
        )
    ),

    STRUCT(MagnetarTextRef,
        FIELDS(
            uint64_t pageId;
            uint32_t length;
            uint32_t crc32c;
        )
    ),

    STRUCT(MagnetarPagerOptions,
        FIELDS(
            size_t cacheCapacity;
            uint32_t openFlags;
            MODULE_TYPE(Memory, Allocator) allocator;
        )
    ),

    STRUCT(MagnetarPageHeader,
        FIELDS(
            uint64_t pageId;
            uint64_t txId;
            uint16_t kind;
            uint16_t flags;
            uint16_t itemCount;
            uint16_t freeSpaceOffset;
            uint32_t reserved;
            uint32_t crc32c;
        )
    ),

    STRUCT(MagnetarMeta,
        FIELDS(
            uint32_t formatVersion;
            uint32_t pageSize;
            uint64_t txId;
            uint64_t catalogRootPage;
            uint64_t freeListRootPage;
            uint64_t totalPages;
        )
    ),

    STRUCT(MagnetarPagerStats,
        FIELDS(
            uint64_t txId;
            uint64_t totalPages;
            uint64_t freePageCount;
            size_t cachedPages;
            size_t dirtyPages;
            uint64_t cacheHits;
            uint64_t cacheMisses;
        )
    ),

    INTERNAL(
        ENUM(MagnetarConst, DATABASE_MAGNETAR_INTERNAL_CONST_TABLE),

        FUNCTION_INLINE(uint16_t, ReadLE16, (const unsigned char *p), {
          return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8U));
        }),

        FUNCTION_INLINE(uint32_t, ReadLE32, (const unsigned char *p), {
          return (uint32_t)p[0] | ((uint32_t)p[1] << 8U) |
                 ((uint32_t)p[2] << 16U) | ((uint32_t)p[3] << 24U);
        }),

        FUNCTION_INLINE(uint64_t, ReadLE64, (const unsigned char *p), {
          return (uint64_t)MODULE_IFUNC(Database, ReadLE32)(p) |
                 ((uint64_t)MODULE_IFUNC(Database, ReadLE32)(p + 4) << 32U);
        }),

        PROCEDURE_INLINE(WriteLE16, (unsigned char *p, uint16_t value), {
          p[0] = (unsigned char)(value & 0xFFU);
          p[1] = (unsigned char)((value >> 8U) & 0xFFU);
        }),

        PROCEDURE_INLINE(WriteLE32, (unsigned char *p, uint32_t value), {
          p[0] = (unsigned char)(value & 0xFFU);
          p[1] = (unsigned char)((value >> 8U) & 0xFFU);
          p[2] = (unsigned char)((value >> 16U) & 0xFFU);
          p[3] = (unsigned char)((value >> 24U) & 0xFFU);
        }),

        PROCEDURE_INLINE(WriteLE64, (unsigned char *p, uint64_t value), {
          MODULE_IFUNC(Database, WriteLE32)(p, (uint32_t)value);
          MODULE_IFUNC(Database, WriteLE32)(p + 4, (uint32_t)(value >> 32U));
        }),

        OPERATION_INLINE(AllocBytes,
                         (const MODULE_TYPE(Memory, Allocator) *allocator,
                          size_t size, void **outPtr), {
          if (outPtr == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          if (allocator != NULL &&
              MODULE_FUNC(Memory, Allocator, IsValid)(allocator)) {
            return MODULE_FUNC(Memory, Allocator, Alloc)(allocator, size,
                                                         outPtr);
          }
          *outPtr = malloc(size > 0U ? size : 1U);
          return (*outPtr != NULL) ? STATUS_CONST(SUCCESS)
                                   : STATUS_CONST(OUT_OF_MEMORY);
        }),

        OPERATION_INLINE(ReallocBytes,
                         (const MODULE_TYPE(Memory, Allocator) *allocator,
                          void *ptr, size_t oldSize, size_t newSize,
                          void **outPtr), {
          if (outPtr == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          if (allocator != NULL &&
              MODULE_FUNC(Memory, Allocator, IsValid)(allocator)) {
            return MODULE_FUNC(Memory, Allocator, Realloc)(
                allocator, ptr, oldSize, newSize, outPtr);
          }
          *outPtr = realloc(ptr, newSize > 0U ? newSize : 1U);
          return (*outPtr != NULL) ? STATUS_CONST(SUCCESS)
                                   : STATUS_CONST(OUT_OF_MEMORY);
        }),

        PROCEDURE_INLINE(FreeBytes,
                         (const MODULE_TYPE(Memory, Allocator) *allocator,
                          void *ptr, size_t size), {
          if (ptr == NULL) {
            return;
          }
          if (allocator != NULL &&
              MODULE_FUNC(Memory, Allocator, IsValid)(allocator)) {
            MODULE_FUNC(Memory, Allocator, Free)(allocator, ptr, size);
          } else {
            free(ptr);
          }
        }),

        FUNCTION_INLINE(uint32_t, ComputePageCRC32C,
                        (const unsigned char *pageBytes), {
          uint32_t crc = MODULE_FUNC(Security, CRC32C, ComputeUInt32)(
              0U, pageBytes,
              (size_t)MODULE_CONST(Database, Internal, PAGE_CRC_OFFSET));
          return MODULE_FUNC(Security, CRC32C, ComputeUInt32)(
              crc,
              pageBytes +
                  (size_t)MODULE_CONST(Database, Internal, PAGE_HEADER_SIZE),
              (size_t)MODULE_CONST(Database, Internal, PAGE_PAYLOAD_SIZE));
        }),

        PROCEDURE_INLINE(EncodePageHeader,
                         (unsigned char *pageBytes,
                          const MODULE_TYPE(Database, MagnetarPageHeader)
                              *header), {
          uint32_t crc;
          MODULE_IFUNC(Database, WriteLE64)(pageBytes + 0U, header->pageId);
          MODULE_IFUNC(Database, WriteLE64)(pageBytes + 8U, header->txId);
          MODULE_IFUNC(Database, WriteLE16)(pageBytes + 16U, header->kind);
          MODULE_IFUNC(Database, WriteLE16)(pageBytes + 18U, header->flags);
          MODULE_IFUNC(Database, WriteLE16)(pageBytes + 20U, header->itemCount);
          MODULE_IFUNC(Database, WriteLE16)(pageBytes + 22U,
                                            header->freeSpaceOffset);
          MODULE_IFUNC(Database, WriteLE32)(pageBytes + 24U, header->reserved);
          crc = MODULE_IFUNC(Database, ComputePageCRC32C)(pageBytes);
          MODULE_IFUNC(Database, WriteLE32)(
              pageBytes +
                  (size_t)MODULE_CONST(Database, Internal, PAGE_CRC_OFFSET),
              crc);
        }),

        OPERATION_INLINE(DecodePageHeader,
                         (const unsigned char *pageBytes,
                          MODULE_TYPE(Database, MagnetarPageHeader)
                              *outHeader), {
          uint32_t storedCrc;
          uint32_t actualCrc;
          if (pageBytes == NULL || outHeader == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          storedCrc = MODULE_IFUNC(Database, ReadLE32)(
              pageBytes +
              (size_t)MODULE_CONST(Database, Internal, PAGE_CRC_OFFSET));
          actualCrc = MODULE_IFUNC(Database, ComputePageCRC32C)(pageBytes);
          if (storedCrc != actualCrc) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          outHeader->pageId = MODULE_IFUNC(Database, ReadLE64)(pageBytes + 0U);
          outHeader->txId = MODULE_IFUNC(Database, ReadLE64)(pageBytes + 8U);
          outHeader->kind = MODULE_IFUNC(Database, ReadLE16)(pageBytes + 16U);
          outHeader->flags = MODULE_IFUNC(Database, ReadLE16)(pageBytes + 18U);
          outHeader->itemCount =
              MODULE_IFUNC(Database, ReadLE16)(pageBytes + 20U);
          outHeader->freeSpaceOffset =
              MODULE_IFUNC(Database, ReadLE16)(pageBytes + 22U);
          outHeader->reserved =
              MODULE_IFUNC(Database, ReadLE32)(pageBytes + 24U);
          outHeader->crc32c = storedCrc;
          return STATUS_CONST(SUCCESS);
        }),

        PROCEDURE_INLINE(EncodeMetaPage,
                         (unsigned char *pageBytes, uint64_t pageId,
                          const MODULE_TYPE(Database, MagnetarMeta) *meta), {
          MODULE_TYPE(Database, MagnetarPageHeader) header;
          unsigned char *payload =
              pageBytes +
              (size_t)MODULE_CONST(Database, Internal, PAGE_HEADER_SIZE);
          memset(pageBytes, 0,
                 (size_t)MODULE_CONST(Database, Internal, PAGE_SIZE));
          payload[0] =
              (unsigned char)MODULE_CONST(Database, Internal, MAGIC_0);
          payload[1] =
              (unsigned char)MODULE_CONST(Database, Internal, MAGIC_1);
          payload[2] =
              (unsigned char)MODULE_CONST(Database, Internal, MAGIC_2);
          payload[3] =
              (unsigned char)MODULE_CONST(Database, Internal, MAGIC_3);
          MODULE_IFUNC(Database, WriteLE32)(payload + 4U, meta->formatVersion);
          MODULE_IFUNC(Database, WriteLE32)(payload + 8U, meta->pageSize);
          MODULE_IFUNC(Database, WriteLE32)(payload + 12U, 0U);
          MODULE_IFUNC(Database, WriteLE64)(payload + 16U, meta->txId);
          MODULE_IFUNC(Database, WriteLE64)(payload + 24U,
                                            meta->catalogRootPage);
          MODULE_IFUNC(Database, WriteLE64)(payload + 32U,
                                            meta->freeListRootPage);
          MODULE_IFUNC(Database, WriteLE64)(payload + 40U, meta->totalPages);

          header.pageId = pageId;
          header.txId = meta->txId;
          header.kind =
              (uint16_t)MODULE_CONST(Database, MagnetarPageKind, META);
          header.flags =
              (uint16_t)MODULE_CONST(Database, MagnetarPageFlag, NONE);
          header.itemCount = 0U;
          header.freeSpaceOffset = 0U;
          header.reserved = 0U;
          header.crc32c = 0U;
          MODULE_IFUNC(Database, EncodePageHeader)(pageBytes, &header);
        }),

        OPERATION_INLINE(DecodeMetaPage,
                         (const unsigned char *pageBytes,
                          uint64_t expectedPageId,
                          MODULE_TYPE(Database, MagnetarMeta) *outMeta), {
          MODULE_TYPE(Database, MagnetarPageHeader) header;
          MODULE_TYPE(Database, MagnetarMeta) meta;
          const unsigned char *payload =
              pageBytes +
              (size_t)MODULE_CONST(Database, Internal, PAGE_HEADER_SIZE);
          OPSTATUS status;

          if (pageBytes == NULL || outMeta == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          status = MODULE_IFUNC(Database, DecodePageHeader)(pageBytes, &header);
          if (status != STATUS_CONST(SUCCESS)) {
            return status;
          }
          if (header.kind !=
                  (uint16_t)MODULE_CONST(Database, MagnetarPageKind, META) ||
              header.pageId != expectedPageId) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          if (payload[0] !=
                  (unsigned char)MODULE_CONST(Database, Internal, MAGIC_0) ||
              payload[1] !=
                  (unsigned char)MODULE_CONST(Database, Internal, MAGIC_1) ||
              payload[2] !=
                  (unsigned char)MODULE_CONST(Database, Internal, MAGIC_2) ||
              payload[3] !=
                  (unsigned char)MODULE_CONST(Database, Internal, MAGIC_3)) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          meta.formatVersion = MODULE_IFUNC(Database, ReadLE32)(payload + 4U);
          meta.pageSize = MODULE_IFUNC(Database, ReadLE32)(payload + 8U);
          meta.txId = MODULE_IFUNC(Database, ReadLE64)(payload + 16U);
          meta.catalogRootPage =
              MODULE_IFUNC(Database, ReadLE64)(payload + 24U);
          meta.freeListRootPage =
              MODULE_IFUNC(Database, ReadLE64)(payload + 32U);
          meta.totalPages = MODULE_IFUNC(Database, ReadLE64)(payload + 40U);

          if (meta.formatVersion !=
                  (uint32_t)MODULE_CONST(Database, Internal, FORMAT_VERSION) ||
              meta.pageSize !=
                  (uint32_t)MODULE_CONST(Database, Internal, PAGE_SIZE) ||
              meta.totalPages <
                  (uint64_t)MODULE_CONST(Database, Internal,
                                         FIRST_DATA_PAGE_ID) ||
              meta.txId != header.txId) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          *outMeta = meta;
          return STATUS_CONST(SUCCESS);
        })
    )
));

/* EOF */
