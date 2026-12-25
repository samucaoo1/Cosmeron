#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* StandardDir X-Macro Table                                                  */
/* ========================================================================== */

#define SYSTEM_STANDARD_DIR_COL_NAME(NAME, VALUE) NAME
#define SYSTEM_STANDARD_DIR_COL_VALUE(NAME, VALUE) VALUE
#define SYSTEM_STANDARD_DIR_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(SYSTEM_STANDARD_DIR_COL_, FIELD) ROW

#define SYSTEM_STANDARD_DIR_TABLE(X)                                           \
  X((HOME, 0))                                                                 \
  X((CONFIG, 1))                                                               \
  X((DATA, 2))                                                                 \
  X((CACHE, 3))                                                                \
  X((STATE, 4))                                                                \
  X((RUNTIME, 5))                                                              \
  X((TEMP, 6))                                                                 \
  X((EXECUTABLE, 7))                                                           \
  X((CURRENT, 8))

/* ========================================================================== */
/* Enum & Package Declaration: System_StandardDir & System_Paths              */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), System,
    ENUM_EX(StandardDir, SYSTEM_STANDARD_DIR_TABLE, QUALIFIED),

    PACKAGE(Paths,
        OPERATION(Get,
                  (MODULE_ENUM(System, StandardDir) dir, char *output,
                   size_t capacity, size_t *outRequired)),
        OPERATION(Home,
                  (char *output, size_t capacity, size_t *outRequired)),
        OPERATION(Config,
                  (char *output, size_t capacity, size_t *outRequired)),
        OPERATION(Data,
                  (char *output, size_t capacity, size_t *outRequired)),
        OPERATION(Cache,
                  (char *output, size_t capacity, size_t *outRequired)),
        OPERATION(State,
                  (char *output, size_t capacity, size_t *outRequired)),
        OPERATION(Runtime,
                  (char *output, size_t capacity, size_t *outRequired)),
        OPERATION(Temp,
                  (char *output, size_t capacity, size_t *outRequired)),
        OPERATION(Executable,
                  (char *output, size_t capacity, size_t *outRequired)),
        OPERATION(CurrentDir,
                  (char *output, size_t capacity, size_t *outRequired)),
        OPERATION(SetCurrentDir, (const char *path))
    )
));

#include "Impl/Paths.impl"

/* EOF */
