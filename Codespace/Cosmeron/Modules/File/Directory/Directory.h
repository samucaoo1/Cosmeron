#pragma once

#include "../Impl/Common.inc"
#include "../Path/Path.h"
#include "../Entry/Entry.h"

/* ========================================================================== */
/* Platform-Specific Native Directory Handle (Internal Struct)                */
/* ========================================================================== */

#if OS_WINDOWS
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    ISTRUCT(DirectoryNative,
        FIELDS(
            HANDLE handle;
            WIN32_FIND_DATAW entry;
            char *name;
            bool first;
        )
    )
));
#else
COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    ISTRUCT(DirectoryNative,
        FIELDS(
            DIR *handle;
            char *path;
        )
    )
));
#endif

/* ========================================================================== */
/* Object & Package Declaration: File_DirectoryIterator & File_Directory      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    OBJECT(DirectoryIterator,
        FIELDS(
            MODULE_ITYPE(File, DirectoryNative) native;
        ),
        OPERATION(Open, (const char *path)),
        OPERATION(Next,
                  (MODULE_TYPE(File, DirEntry) *outEntry, bool *outFound)),
        OPERATION(Close, ()),
        CONST_PREDICATE_INLINE(IsOpen, (), {
          return self != NULL && self->native.handle != NULL;
        })
    ),

    PACKAGE(Directory,
        OPERATION(Create, (const char *path)),
        OPERATION(CreateAll, (const char *path)),
        OPERATION(Remove, (const char *path)),
        OPERATION(RemoveAll, (const char *path))
    )
));

#include "Impl/Directory.impl"

/* EOF */
