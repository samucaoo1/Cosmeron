#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Delegate Declaration: SystemEnvVisitor                                     */
/* ========================================================================== */

COSMERON_PROTECTED(DELEGATE_PREDICATE(SystemEnvVisitor,
                                      (const char *key, const char *value)));

/* ========================================================================== */
/* Package Declaration: System_Env                                            */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), System,
    PACKAGE(Env,
        OPERATION(Get,
                  (const char *name, char *output, size_t capacity,
                   size_t *outRequired)),
        PREDICATE(Exists, (const char *name)),
        OPERATION(Set, (const char *name, const char *value)),
        OPERATION(Unset, (const char *name)),
        OPERATION(Iterate, (TDELEGATE(SystemEnvVisitor) visitor))
    )
));

#include "Impl/Env.impl"

/* EOF */
