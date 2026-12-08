#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Package Declaration: CLI_Arguments                                         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), CLI,
    PACKAGE(Arguments,
        FUNCTION(MODULE_TYPE(CLI, Arguments), Create, (int argc, char **argv)),
        FUNCTION(size_t, Count,
                 (const MODULE_TYPE(CLI, Arguments) *arguments,
                  const char *name)),
        PREDICATE(Has,
                  (const MODULE_TYPE(CLI, Arguments) *arguments,
                   const char *name)),
        OPERATION(StringAt,
                  (const MODULE_TYPE(CLI, Arguments) *arguments,
                   const char *name, size_t occurrence, const char **outValue)),
        OPERATION(String,
                  (const MODULE_TYPE(CLI, Arguments) *arguments,
                   const char *name, const char **outValue)),
        OPERATION(ViewAt,
                  (const MODULE_TYPE(CLI, Arguments) *arguments,
                   const char *name, size_t occurrence,
                   MODULE_TYPE(Text, View8) *outValue)),
        OPERATION(View,
                  (const MODULE_TYPE(CLI, Arguments) *arguments,
                   const char *name, MODULE_TYPE(Text, View8) *outValue)),
        OPERATION(I64,
                  (const MODULE_TYPE(CLI, Arguments) *arguments,
                   const char *name, int64_t *outValue)),
        OPERATION(U64,
                  (const MODULE_TYPE(CLI, Arguments) *arguments,
                   const char *name, uint64_t *outValue)),
        OPERATION(F64,
                  (const MODULE_TYPE(CLI, Arguments) *arguments,
                   const char *name, double *outValue))
    )
));

#include "Impl/Arguments.impl"

/* EOF */
