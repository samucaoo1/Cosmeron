#pragma once

#include "../LanguageTag/LanguageTag.h"
#include "../../Chrono/Calendar/Calendar.h"

/* ========================================================================== */
/* X-Macro Tables (Row-Tuple Pattern)                                         */
/* ========================================================================== */

#define LOCALE_DATE_STYLE_COL_NAME(NAME, VALUE) NAME
#define LOCALE_DATE_STYLE_COL_VALUE(NAME, VALUE) VALUE
#define LOCALE_DATE_STYLE_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(LOCALE_DATE_STYLE_COL_, FIELD) ROW

#define LOCALE_DATE_STYLE_TABLE(X)                                             \
  X((ISO, 0))                                                                  \
  X((SHORT, 1))                                                                \
  X((MEDIUM, 2))                                                               \
  X((LONG, 3))

#define LOCALE_DATE_ORDER_COL_NAME(NAME, VALUE) NAME
#define LOCALE_DATE_ORDER_COL_VALUE(NAME, VALUE) VALUE
#define LOCALE_DATE_ORDER_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(LOCALE_DATE_ORDER_COL_, FIELD) ROW

#define LOCALE_DATE_ORDER_TABLE(X)                                             \
  X((YMD, 0))                                                                  \
  X((DMY, 1))                                                                  \
  X((MDY, 2))

/* ========================================================================== */
/* Declarative Profile Struct & Format Package                                */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Locale,
    ENUM_EX(DateStyle, LOCALE_DATE_STYLE_TABLE, QUALIFIED),
    ENUM_EX(DateOrder, LOCALE_DATE_ORDER_TABLE, QUALIFIED),

    STRUCT(LocaleProfile,
        FIELDS(
            MODULE_TYPE(Locale, LanguageTag) tag;
            char decimalSep;
            char groupSep;
            char currencySymbol[MODULE_CONST(Locale, Internal, CURRENCY_MAX)];
            bool currencyPrefix;
            bool currencySpace;
            MODULE_ENUM(Locale, DateOrder) dateOrder;
            char dateSep;
            const char *monthShort[12];
            const char *monthLong[12];
            const char *dateConnector;
        )
    ),

    PACKAGE(Format,
        OPERATION(ProfileForTag,
                  (const MODULE_TYPE(Locale, LanguageTag) *tag,
                   MODULE_TYPE(Locale, LocaleProfile) *outProfile)),
        OPERATION(Int64,
                  (const MODULE_TYPE(Locale, LocaleProfile) *profile,
                   int64_t value, bool grouping, char *dst, size_t capacity,
                   size_t *outWritten)),
        OPERATION(UInt64,
                  (const MODULE_TYPE(Locale, LocaleProfile) *profile,
                   uint64_t value, bool grouping, char *dst, size_t capacity,
                   size_t *outWritten)),
        OPERATION(Float64,
                  (const MODULE_TYPE(Locale, LocaleProfile) *profile,
                   double value, uint8_t decimals, bool grouping, char *dst,
                   size_t capacity, size_t *outWritten)),
        OPERATION(Percent,
                  (const MODULE_TYPE(Locale, LocaleProfile) *profile,
                   double ratio, uint8_t decimals, bool grouping, char *dst,
                   size_t capacity, size_t *outWritten)),
        OPERATION(Currency,
                  (const MODULE_TYPE(Locale, LocaleProfile) *profile,
                   double amount, const char *symbolOverride, char *dst,
                   size_t capacity, size_t *outWritten)),
        OPERATION(Date,
                  (const MODULE_TYPE(Locale, LocaleProfile) *profile,
                   const MODULE_TYPE(Chrono, Date) *date,
                   MODULE_ENUM(Locale, DateStyle) style, char *dst,
                   size_t capacity, size_t *outWritten))
    )
));

#include "Impl/Format.impl"

/* EOF */
