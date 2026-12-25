#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Object Declarations: IPC_Channel & IPC_ChannelListener                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), IPC,
    OBJECT(Channel,
        FIELDS(
            intptr_t handle;
            bool open;
        ),
        OPERATION(Connect, (const char *name)),
        OPERATION(Read, (void *buffer, size_t capacity, size_t *outRead)),
        OPERATION(Write, (const void *data, size_t size, size_t *outWritten)),
        OPERATION(SendMessage, (const void *data, size_t size)),
        OPERATION(RecvMessage,
                  (void *buffer, size_t capacity, size_t *outSize)),
        OPERATION(SetBlocking, (bool blocking)),
        CONST_FUNCTION_INLINE(intptr_t, NativeHandle, (), {
          return self != NULL ? self->handle : -1;
        }),
        PROCEDURE(Close, ())
    ),

    OBJECT(ChannelListener,
        FIELDS(
            intptr_t handle;
            char osPath[MODULE_CONST(IPC, Internal, MAX_OS_NAME_BYTES)];
            bool listening;
        ),
        OPERATION(Listen, (const char *name)),
        OPERATION(Accept, (MODULE_TYPE(IPC, Channel) *outChannel)),
        CONST_FUNCTION_INLINE(intptr_t, NativeHandle, (), {
          return self != NULL ? self->handle : -1;
        }),
        PROCEDURE(Close, ()),
        OPERATION(Unlink, (const char *name))
    )
));

#include "Impl/Channel.impl"

/* EOF */
