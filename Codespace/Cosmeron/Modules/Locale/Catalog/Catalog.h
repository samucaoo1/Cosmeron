#pragma once

#include "../Format/Format.h"
#include "../Plural/Plural.h"
#include "../../../Core/Types/TaggedUnion.h"
#include "../../Parsing/JSON/JSON.h"

/* ========================================================================== */
/* Declarative Catalog Types & Object (Typed Interpolation via TaggedUnion)   */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Locale,
    STRUCT(PluralForms,
        FIELDS(
            const char *forms[MODULE_CONST(Locale, Internal,
                                           PLURAL_FORM_COUNT)];
        )
    ),

    STRUCT(MessageEntry,
        FIELDS(
            const char *key;
            const char *text;
        )
    ),

    ISTRUCT(CatalogEntry,
        FIELDS(
            char *key;
            const char *text;
            const char *pluralForms[MODULE_CONST(Locale, Internal,
                                                 PLURAL_FORM_COUNT)];
            bool isPlural;
            bool ownsText;
            bool ownsKey;
        )
    ),

    OBJECT(Catalog,
        FIELDS(
            MODULE_TYPE(Locale, LanguageTag) tag;
            MODULE_TYPE(Locale, LocaleProfile) profile;
            const struct MODULE_TYPE(Locale, Catalog) *fallback;
            MODULE_ITYPE(Locale, CatalogEntry) *entries;
            size_t count;
            size_t capacity;
        ),
        OPERATION(Create,
                  (const MODULE_TYPE(Locale, LanguageTag) *tag,
                   size_t initialCapacity)),
        PROCEDURE(Destroy, ()),
        PROCEDURE(SetFallback,
                  (const MODULE_TYPE(Locale, Catalog) *fallback)),
        OPERATION(Add, (const char *key, const char *text)),
        OPERATION(AddPlural,
                  (const char *key,
                   const MODULE_TYPE(Locale, PluralForms) *forms)),
        OPERATION(AddStaticTable,
                  (const MODULE_TYPE(Locale, MessageEntry) *entries,
                   size_t count)),
        OPERATION(LoadJson, (const char *json, size_t size)),
        CONST_FUNCTION(const char *, Get, (const char *key)),
        CONST_FUNCTION(const char *, GetPlural,
                       (const char *key, int64_t count)),
        CONST_OPERATION(Format,
                        (const char *key,
                         const MODULE_TYPE(Type, TaggedUnion) *args,
                         size_t argCount, char *dst, size_t capacity,
                         size_t *outWritten)),
        CONST_OPERATION(FormatPlural,
                        (const char *key, int64_t count,
                         const MODULE_TYPE(Type, TaggedUnion) *args,
                         size_t argCount, char *dst, size_t capacity,
                         size_t *outWritten))
    )
));

#include "Impl/Catalog.impl"

/* EOF */
