#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* ShmOpenMode X-Macro Table (Row-Tuple Pattern)                              */
/* ========================================================================== */

#define IPC_SHM_OPEN_MODE_COL_NAME(NAME, VALUE) NAME
#define IPC_SHM_OPEN_MODE_COL_VALUE(NAME, VALUE) VALUE
#define IPC_SHM_OPEN_MODE_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(IPC_SHM_OPEN_MODE_COL_, FIELD) ROW

#define IPC_SHM_OPEN_MODE_TABLE(X)                                             \
  X((CREATE, 0))                                                               \
  X((OPEN, 1))                                                                 \
  X((CREATE_OR_OPEN, 2))

/* ========================================================================== */
/* Object Declaration: IPC_SharedMemory                                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), IPC,
    ENUM_EX(ShmOpenMode, IPC_SHM_OPEN_MODE_TABLE, QUALIFIED),

    OBJECT(SharedMemory,
        FIELDS(
            void *data;
            size_t size;
            intptr_t handle;
            char name[MODULE_CONST(IPC, Internal, MAX_OS_NAME_BYTES)];
            bool mapped;
        ),
        OPERATION(Create, (const char *name, size_t size)),
        OPERATION(Open, (const char *name, size_t size)),
        OPERATION(OpenEx,
                  (const char *name, size_t size,
                   MODULE_ENUM(IPC, ShmOpenMode) mode)),
        CONST_FUNCTION_INLINE(void *, Data, (), {
          return self != NULL ? self->data : NULL;
        }),
        CONST_FUNCTION_INLINE(size_t, Size, (), {
          return self != NULL ? self->size : 0U;
        }),
        PROCEDURE(Close, ()),
        OPERATION(Unlink, (const char *name))
    )
));

#include "Impl/SharedMemory.impl"

/* EOF */
