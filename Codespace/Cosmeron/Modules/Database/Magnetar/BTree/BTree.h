#pragma once

#include "../Pager/Pager.h"

/* ========================================================================== */
/* Struct & Packages: Database_MagnetarBTree & Database_MagnetarCursor        */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    STRUCT(MagnetarCursor,
        FIELDS(
            MODULE_TYPE(Database, MagnetarPager) *pager;
            uint64_t rootPage;
            uint64_t pathPages[16];
            uint16_t pathSlots[16];
            uint16_t depth;
            bool valid;
        )
    ),

    PACKAGE(MagnetarBTree,
        OPERATION(Get,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t rootPage, const void *key, size_t keyLen,
                   void *outValue, size_t valueCapacity, size_t *outValueLen)),
        OPERATION(Exists,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t rootPage, const void *key, size_t keyLen,
                   bool *outExists)),
        OPERATION(Insert,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t *ioRootPage, bool isIndex, const void *key,
                   size_t keyLen, const void *value, size_t valueLen)),
        OPERATION(Upsert,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t *ioRootPage, bool isIndex, const void *key,
                   size_t keyLen, const void *value, size_t valueLen)),
        OPERATION(Remove,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t *ioRootPage, bool isIndex, const void *key,
                   size_t keyLen)),
        OPERATION(Count,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t rootPage, uint64_t *outCount)),
        OPERATION(Destroy,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t rootPage)),
        OPERATION(Verify,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t rootPage, bool isIndex, uint64_t *ioCheckedPages))
    ),

    PACKAGE(MagnetarCursor,
        PROCEDURE_INLINE(Init,
                         (MODULE_TYPE(Database, MagnetarCursor) *cursor,
                          MODULE_TYPE(Database, MagnetarPager) *pager,
                          uint64_t rootPage), {
          size_t i;
          if (cursor == NULL) {
            return;
          }
          cursor->pager = pager;
          cursor->rootPage = rootPage;
          cursor->depth = 0U;
          cursor->valid = false;
          for (i = 0U; i < (size_t)MODULE_CONST(Database, Internal,
                                                BTREE_MAX_DEPTH);
               ++i) {
            cursor->pathPages[i] = 0U;
            cursor->pathSlots[i] = 0U;
          }
        }),

        PREDICATE_INLINE(IsValid,
                         (const MODULE_TYPE(Database, MagnetarCursor) *cursor),
                         {
                           return cursor != NULL && cursor->valid &&
                                  cursor->depth > 0U;
                         }),

        OPERATION(SeekFirst, (MODULE_TYPE(Database, MagnetarCursor) *cursor)),
        OPERATION(SeekLast, (MODULE_TYPE(Database, MagnetarCursor) *cursor)),
        OPERATION(SeekGte,
                  (MODULE_TYPE(Database, MagnetarCursor) *cursor,
                   const void *key, size_t keyLen)),
        OPERATION(Next, (MODULE_TYPE(Database, MagnetarCursor) *cursor)),
        OPERATION(Prev, (MODULE_TYPE(Database, MagnetarCursor) *cursor)),
        OPERATION(Current,
                  (const MODULE_TYPE(Database, MagnetarCursor) *cursor,
                   void *outKey, size_t keyCapacity, size_t *outKeyLen,
                   void *outValue, size_t valueCapacity, size_t *outValueLen))
    )
));

#include "Impl/BTree.impl"

/* EOF */
