#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Struct & Package Declaration: Database_MagnetarPager                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    /* Zero initialization is the closed state. */
    STRUCT(MagnetarPager,
        FIELDS(
            void *native;
        )
    ),

    PACKAGE(MagnetarPager,
        FUNCTION_INLINE(MODULE_TYPE(Database, MagnetarPagerOptions),
                        DefaultOptions, (void), {
          MODULE_TYPE(Database, MagnetarPagerOptions) options;
          options.cacheCapacity = (size_t)MODULE_CONST(
              Database, Internal, DEFAULT_CACHE_CAPACITY);
          options.openFlags =
              (uint32_t)MODULE_CONST(Database, MagnetarOpenFlag, READ_WRITE) |
              (uint32_t)MODULE_CONST(Database, MagnetarOpenFlag, CREATE);
          options.allocator.context = NULL;
          options.allocator.ops = NULL;
          return options;
        }),

        PREDICATE_INLINE(IsOpen,
                         (const MODULE_TYPE(Database, MagnetarPager) *pager), {
          return pager != NULL && pager->native != NULL;
        }),

        OPERATION(Open,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   const char *path,
                   const MODULE_TYPE(Database, MagnetarPagerOptions) *options)),
        OPERATION(Close, (MODULE_TYPE(Database, MagnetarPager) *pager)),
        OPERATION(BeginWrite, (MODULE_TYPE(Database, MagnetarPager) *pager)),
        OPERATION(CommitWrite, (MODULE_TYPE(Database, MagnetarPager) *pager)),
        OPERATION(RollbackWrite,
                  (MODULE_TYPE(Database, MagnetarPager) *pager)),
        OPERATION(ReadPage,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t pageId, unsigned char *outPageBytes,
                   MODULE_TYPE(Database, MagnetarPageHeader) *outHeader)),
        OPERATION(AllocatePage,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   MODULE_ENUM(Database, MagnetarPageKind) kind,
                   uint64_t *outPageId, unsigned char *outPageBytes)),
        OPERATION(WritePage,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t pageId,
                   MODULE_ENUM(Database, MagnetarPageKind) kind,
                   uint16_t flags, uint16_t itemCount,
                   uint16_t freeSpaceOffset, const unsigned char *pageBytes)),
        OPERATION(FreePage,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t pageId)),
        OPERATION(GetMeta,
                  (const MODULE_TYPE(Database, MagnetarPager) *pager,
                   MODULE_TYPE(Database, MagnetarMeta) *outMeta)),
        OPERATION(SetCatalogRoot,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   uint64_t catalogRootPage)),
        OPERATION(Stats,
                  (const MODULE_TYPE(Database, MagnetarPager) *pager,
                   MODULE_TYPE(Database, MagnetarPagerStats) *outStats))
    )
));

#include "Impl/Pager.impl"

/* EOF */
