#pragma once

#include "../Impl/Common.inc"
#include "../Stream/Stream.h"
#include "../../Chrono/Clock/Clock.h"

/* ========================================================================== */
/* Kind & InfoFlag X-Macro Tables                                             */
/* ========================================================================== */

#define FILE_KIND_COL_NAME(NAME, VALUE) NAME
#define FILE_KIND_COL_VALUE(NAME, VALUE) VALUE
#define FILE_KIND_GET(FIELD, ROW) PP_OP_CAT2(FILE_KIND_COL_, FIELD) ROW

#define FILE_KIND_TABLE(X)                                                     \
  X((UNKNOWN, 0))                                                              \
  X((REGULAR, 1))                                                              \
  X((DIRECTORY, 2))                                                            \
  X((LINK, 3))                                                                 \
  X((OTHER, 4))

#define FILE_INFO_FLAG_COL_NAME(NAME, VALUE) NAME
#define FILE_INFO_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define FILE_INFO_FLAG_GET(FIELD, ROW)                                         \
  PP_OP_CAT2(FILE_INFO_FLAG_COL_, FIELD) ROW

#define FILE_INFO_FLAG_TABLE(X)                                                \
  X((NONE, 0U))                                                                \
  X((MODIFIED, (1U << 0)))                                                     \
  X((ACCESSED, (1U << 1)))

/* ========================================================================== */
/* Pure POD Structs & Entry Package                                           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    ENUM_EX(Kind, FILE_KIND_TABLE, QUALIFIED),
    ENUM_EX(InfoFlag, FILE_INFO_FLAG_TABLE, QUALIFIED),

    STRUCT(Info,
        FIELDS(
            MODULE_ENUM(File, Kind) kind;
            uint64_t size;
            MODULE_TYPE(Chrono, Instant) modified;
            MODULE_TYPE(Chrono, Instant) accessed;
            uint32_t available;
        )
    ),

    STRUCT(DirEntry,
        FIELDS(
            const char *name;
            MODULE_ENUM(File, Kind) kind;
        )
    ),

    PACKAGE(Entry,
        OPERATION(Info,
                  (const char *path, bool followLinks,
                   MODULE_TYPE(File, Info) *outInfo)),
        OPERATION(Exists, (const char *path, bool *outExists)),
        OPERATION(Copy,
                  (const char *source, const char *destination, bool replace)),
        OPERATION(Move,
                  (const char *source, const char *destination, bool replace)),
        OPERATION(Remove, (const char *path)),
        OPERATION(CreateSymlink, (const char *target, const char *linkPath)),
        OPERATION(ReadLink,
                  (const char *linkPath, char *output, size_t capacity,
                   size_t *outRequired))
    )
));

#include "Impl/Entry.impl"

/* EOF */
