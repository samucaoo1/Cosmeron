#pragma once

#include "../Impl/Common.inc"
#include "../../File/Directory/Directory.h"

/* ========================================================================== */
/* Object Declaration: Test_TempDir                                           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Test,
    OBJECT(TempDir,
        FIELDS(
            char path[CNS(Test, Internal, TEMPDIR_PATH_MAX)];
            size_t pathLen;
            bool created;
        ),
        OPERATION(Create, (const char *prefix)),
        CONST_FUNCTION_INLINE(const char *, Path, (), {
          return (self != NULL && self->created) ? self->path : "";
        }),
        CONST_PREDICATE_INLINE(IsCreated, (), {
          return self != NULL && self->created;
        }),
        CONST_OPERATION(Join,
                        (const char *relativePath, char *outPath,
                         size_t capacity, size_t *outRequired)),
        CONST_OPERATION(CreateSubDir, (const char *relativePath)),
        CONST_OPERATION(WriteFile,
                        (const char *relativePath, const void *data,
                         size_t size)),
        PROCEDURE(Destroy, ())
    )
));

#include "Impl/TempDir.impl"

/* EOF */
