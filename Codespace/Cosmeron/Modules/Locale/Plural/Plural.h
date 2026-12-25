#pragma once

#include "../LanguageTag/LanguageTag.h"

/* ========================================================================== */
/* PluralCategory X-Macro Table (CLDR Cardinal Rules)                         */
/* ========================================================================== */

#define LOCALE_PLURAL_CATEGORY_COL_NAME(NAME, VALUE) NAME
#define LOCALE_PLURAL_CATEGORY_COL_VALUE(NAME, VALUE) VALUE
#define LOCALE_PLURAL_CATEGORY_GET(FIELD, ROW)                                 \
  PP_OP_CAT2(LOCALE_PLURAL_CATEGORY_COL_, FIELD) ROW

#define LOCALE_PLURAL_CATEGORY_TABLE(X)                                        \
  X((ZERO, 0))                                                                 \
  X((ONE, 1))                                                                  \
  X((TWO, 2))                                                                  \
  X((FEW, 3))                                                                  \
  X((MANY, 4))                                                                 \
  X((OTHER, 5))

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Locale,
    ENUM_EX(PluralCategory, LOCALE_PLURAL_CATEGORY_TABLE, QUALIFIED),

    PACKAGE(Plural,
        FUNCTION(MODULE_ENUM(Locale, PluralCategory), SelectInt,
                 (const MODULE_TYPE(Locale, LanguageTag) *tag, int64_t count)),
        FUNCTION(MODULE_ENUM(Locale, PluralCategory), SelectFloat,
                 (const MODULE_TYPE(Locale, LanguageTag) *tag, double value,
                  uint8_t fractionDigits))
    )
));

#include "Impl/Plural.impl"

/* EOF */
