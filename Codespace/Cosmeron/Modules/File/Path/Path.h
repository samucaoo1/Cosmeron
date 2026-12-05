#pragma once

#include "../Impl/Common.inc"
#include "../../Text/View/View.h"

/* ========================================================================== */
/* Package Declaration: File_Path                                             */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    PACKAGE(Path,
        OPERATION(Join,
                  (const char *base, const char *part, char *output,
                   size_t capacity, size_t *outRequired)),
        OPERATION(Normalize,
                  (const char *path, char *output, size_t capacity,
                   size_t *outRequired)),
        OPERATION(Parent,
                  (const char *path, char *output, size_t capacity,
                   size_t *outRequired)),
        FUNCTION(const char *, Name, (const char *path)),
        FUNCTION(const char *, Extension, (const char *path)),
        PREDICATE(IsAbsolute, (const char *path)),
        OPERATION(Resolve,
                  (const char *path, char *output, size_t capacity,
                   size_t *outRequired)),
        OPERATION(TempDir,
                  (char *output, size_t capacity, size_t *outRequired)),
        OPERATION(CurrentDir,
                  (char *output, size_t capacity, size_t *outRequired)),

        SPACE(View,
            FUNCTION(MODULE_TYPE(Text, View8), Name,
                     (MODULE_TYPE(Text, View8) path)),
            FUNCTION(MODULE_TYPE(Text, View8), Extension,
                     (MODULE_TYPE(Text, View8) path)),
            FUNCTION(MODULE_TYPE(Text, View8), Stem,
                     (MODULE_TYPE(Text, View8) path)),
            FUNCTION(MODULE_TYPE(Text, View8), Parent,
                     (MODULE_TYPE(Text, View8) path)),
            PREDICATE(IsAbsolute, (MODULE_TYPE(Text, View8) path))
        )
    )
));

#include "Impl/Path.impl"

/* EOF */
