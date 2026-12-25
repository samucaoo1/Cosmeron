#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* PipeMode X-Macro Table                                                     */
/* ========================================================================== */

#define SYSTEM_PIPE_MODE_COL_NAME(NAME, VALUE) NAME
#define SYSTEM_PIPE_MODE_COL_VALUE(NAME, VALUE) VALUE
#define SYSTEM_PIPE_MODE_GET(FIELD, ROW)                                       \
  PP_OP_CAT2(SYSTEM_PIPE_MODE_COL_, FIELD) ROW

#define SYSTEM_PIPE_MODE_TABLE(X)                                              \
  X((INHERIT, 0))                                                              \
  X((PIPE, 1))                                                                 \
  X((NULL_DEVICE, 2))                                                          \
  X((MERGE_STDOUT, 3))

/* ========================================================================== */
/* Structs & Objects: System_PipeMode, System_TPipe, System_TProcess          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), System,
    ENUM_EX(PipeMode, SYSTEM_PIPE_MODE_TABLE, QUALIFIED),

    STRUCT(ProcessOptions,
        FIELDS(
            const char *executable;
            const char *const *args;
            const char *workingDirectory;
            const char *const *environment;
            MODULE_ENUM(System, PipeMode) stdinMode;
            MODULE_ENUM(System, PipeMode) stdoutMode;
            MODULE_ENUM(System, PipeMode) stderrMode;
            bool detached;
        )
    ),

    STRUCT(ProcessExit,
        FIELDS(
            int32_t exitCode;
            int32_t termSignal;
            bool exitedNormally;
            bool terminatedBySignal;
            bool timedOut;
        )
    ),

    OBJECT(Pipe,
        FIELDS(
            intptr_t handle;
            bool isOpen;
        ),
        OPERATION(Read,
                  (void *buffer, size_t capacity, size_t *outBytesRead)),
        OPERATION(Write,
                  (const void *buffer, size_t size, size_t *outBytesWritten)),
        OPERATION(SetNonBlocking, (bool enabled)),
        OPERATION(Close, ()),
        CONST_PREDICATE_INLINE(IsOpen, (), {
          return self != NULL && self->isOpen;
        }),
        CONST_FUNCTION_INLINE(intptr_t, NativeHandle, (), {
          return (self != NULL && self->isOpen)
                     ? self->handle
                     : (intptr_t)CNS(System, Internal, INVALID_HANDLE_INT);
        })
    ),

    OBJECT(Process,
        FIELDS(
            intptr_t nativeHandle;
            uint64_t pid;
            MODULE_TYPE(System, Pipe) stdinPipe;
            MODULE_TYPE(System, Pipe) stdoutPipe;
            MODULE_TYPE(System, Pipe) stderrPipe;
            bool isRunning;
            bool hasExited;
            MODULE_TYPE(System, ProcessExit) cachedExit;
        ),
        OPERATION(Spawn, (const MODULE_TYPE(System, ProcessOptions) *options)),
        OPERATION(Wait, (MODULE_TYPE(System, ProcessExit) *outExit)),
        OPERATION(WaitTimeout,
                  (uint64_t timeoutMs,
                   MODULE_TYPE(System, ProcessExit) *outExit)),
        OPERATION(TryWait,
                  (bool *outFinished,
                   MODULE_TYPE(System, ProcessExit) *outExit)),
        OPERATION(Terminate, ()),
        OPERATION(Kill, ()),
        OPERATION(Close, ()),
        FUNCTION_INLINE(MODULE_TYPE(System, Pipe) *, Stdin, (), {
          return self != NULL ? &self->stdinPipe : NULL;
        }),
        FUNCTION_INLINE(MODULE_TYPE(System, Pipe) *, Stdout, (), {
          return self != NULL ? &self->stdoutPipe : NULL;
        }),
        FUNCTION_INLINE(MODULE_TYPE(System, Pipe) *, Stderr, (), {
          return self != NULL ? &self->stderrPipe : NULL;
        }),
        CONST_FUNCTION_INLINE(uint64_t, Pid, (), {
          return self != NULL ? self->pid : 0U;
        }),
        CONST_PREDICATE_INLINE(IsRunning, (), {
          return self != NULL && self->isRunning;
        })
    )
));

#include "Impl/Process.impl"

/* EOF */
