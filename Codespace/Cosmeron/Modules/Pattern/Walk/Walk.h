#pragma once

#include "../Glob/Glob.h"
#include "../../File/Directory/Directory.h"

/* ========================================================================== */
/* Pure POD Types: WalkOptions & WalkEntry                                    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Pattern,
    STRUCT(WalkOptions,
        FIELDS(
            uint32_t globFlags;
            size_t maxDepth;
            bool includeFiles;
            bool includeDirectories;
            bool followSymlinks;
        )
    ),

    STRUCT(WalkEntry,
        FIELDS(
            MODULE_TYPE(Text, View8) relativePath;
            MODULE_TYPE(Text, View8) fullPath;
            MODULE_ENUM(File, Kind) kind;
            size_t depth;
        )
    )
));

/* ========================================================================== */
/* Walk Callback Delegate                                                     */
/* ========================================================================== */

COSMERON_PROTECTED(DELEGATE_PREDICATE(
    PatternWalkFn,
    (const MODULE_TYPE(Pattern, WalkEntry) *entry)));

/* ========================================================================== */
/* Package Declaration: Pattern_Walk                                          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Pattern,
    PACKAGE(Walk,
        OPERATION(Glob,
                  (const char *rootDir,
                   MODULE_TYPE(Text, View8) pattern,
                   const MODULE_TYPE(Pattern, WalkOptions) *options,
                   TDELEGATE(PatternWalkFn) callback))
    )
));

#include "Impl/Walk.impl"

/* EOF */
