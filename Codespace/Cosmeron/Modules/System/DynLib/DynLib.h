#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* DynLibFlag X-Macro Table                                                   */
/* ========================================================================== */

#define SYSTEM_DYNLIB_FLAG_COL_NAME(NAME, VALUE) NAME
#define SYSTEM_DYNLIB_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define SYSTEM_DYNLIB_FLAG_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(SYSTEM_DYNLIB_FLAG_COL_, FIELD) ROW

#define SYSTEM_DYNLIB_FLAG_TABLE(X)                                            \
  X((DEFAULT, 0U))                                                             \
  X((LAZY, (1U << 0)))                                                         \
  X((NOW, (1U << 1)))                                                          \
  X((LOCAL, (1U << 2)))                                                        \
  X((GLOBAL, (1U << 3)))

/* ========================================================================== */
/* Declarations: System_DynLibFlag, System_TDynLib & System_DynLibPath        */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), System,
    ENUM_EX(DynLibFlag, SYSTEM_DYNLIB_FLAG_TABLE, QUALIFIED),

    ISTRUCT(DynLibNative,
        FIELDS(
            void *handle;
        )
    ),

    OBJECT(DynLib,
        FIELDS(
            MODULE_ITYPE(System, DynLibNative) native;
            bool isOpen;
        ),
        OPERATION(Open, (const char *path)),
        OPERATION(OpenWithFlags, (const char *path, uint32_t flags)),
        OPERATION(Symbol, (const char *name, void **outSymbol)),
        OPERATION(Close, ()),
        CONST_PREDICATE_INLINE(IsOpen, (), {
          return self != NULL && self->isOpen && self->native.handle != NULL;
        })
    ),

    PACKAGE(DynLibPath,
        FUNCTION(const char *, Prefix, (void)),
        FUNCTION(const char *, Extension, (void)),
        OPERATION(Format,
                  (const char *baseName, char *output, size_t capacity,
                   size_t *outRequired))
    )
));

#include "Impl/DynLib.impl"

/* EOF */
