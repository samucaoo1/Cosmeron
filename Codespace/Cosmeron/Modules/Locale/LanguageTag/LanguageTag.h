#pragma once

#include "../Impl/Common.inc"
#include "../../System/Env/Env.h"

/* ========================================================================== */
/* Struct & Package Declaration: Locale_LanguageTag                           */
/* (Named LanguageTag to avoid ambiguity with Core/Types Type_Tag.)           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Locale,
    STRUCT(LanguageTag,
        FIELDS(
            char language[MODULE_CONST(Locale, Internal, LANGUAGE_MAX)];
            char script[MODULE_CONST(Locale, Internal, SCRIPT_MAX)];
            char region[MODULE_CONST(Locale, Internal, REGION_MAX)];
            bool hasScript;
            bool hasRegion;
        )
    ),

    PACKAGE(LanguageTag,
        OPERATION(Parse,
                  (const char *input,
                   MODULE_TYPE(Locale, LanguageTag) *outTag)),
        OPERATION(Format,
                  (const MODULE_TYPE(Locale, LanguageTag) *tag, char *dst,
                   size_t capacity, size_t *outWritten)),
        FUNCTION(int, MatchScore,
                 (const MODULE_TYPE(Locale, LanguageTag) *requested,
                  const MODULE_TYPE(Locale, LanguageTag) *candidate)),
        OPERATION(DetectSystem, (MODULE_TYPE(Locale, LanguageTag) *outTag))
    )
));

#include "Impl/LanguageTag.impl"

/* EOF */
