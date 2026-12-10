#pragma once

#include "../Schema/Schema.h"

/* ========================================================================== */
/* Struct & Package Declaration: Database_MagnetarEngine                      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    STRUCT(MagnetarEngine,
        FIELDS(
            MODULE_TYPE(Database, MagnetarPager) pager;
            bool open;
            bool writeTxActive;
        )
    ),

    PACKAGE(MagnetarEngine,
        FUNCTION_INLINE(MODULE_TYPE(Database, MagnetarPagerOptions),
                        DefaultOptions, (void), {
          return MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
        }),

        PREDICATE_INLINE(IsOpen,
                         (const MODULE_TYPE(Database, MagnetarEngine) *engine),
                         {
                           return engine != NULL && engine->open &&
                                  MODULE_FUNC(Database, MagnetarPager, IsOpen)(
                                      &engine->pager);
                         }),

        OPERATION(Open,
                  (MODULE_TYPE(Database, MagnetarEngine) *engine,
                   const char *path,
                   const MODULE_TYPE(Database, MagnetarPagerOptions) *options)),
        OPERATION(Close, (MODULE_TYPE(Database, MagnetarEngine) *engine)),
        OPERATION(Stats,
                  (const MODULE_TYPE(Database, MagnetarEngine) *engine,
                   MODULE_TYPE(Database, MagnetarPagerStats) *outStats)),
        OPERATION(Verify,
                  (MODULE_TYPE(Database, MagnetarEngine) *engine,
                   uint64_t *outCheckedPages)),
        OPERATION(BackupTo,
                  (MODULE_TYPE(Database, MagnetarEngine) *engine,
                   const char *destPath)),
        OPERATION(CompactTo,
                  (MODULE_TYPE(Database, MagnetarEngine) *engine,
                   const char *destPath))
    )
));

#include "Impl/Engine.impl"

/* EOF */
