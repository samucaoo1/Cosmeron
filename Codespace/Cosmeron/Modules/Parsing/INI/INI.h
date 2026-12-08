#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Structs & Package Declaration: Parsing_INI                                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Parsing,
    STRUCT(INIEntry,
        FIELDS(
            MODULE_TYPE(Text, View8) section;
            MODULE_TYPE(Text, View8) key;
            MODULE_TYPE(Text, View8) value;
        )
    ),

    STRUCT(INIReader,
        FIELDS(
            MODULE_ITYPE(Parsing, Cursor) cursor;
            MODULE_TYPE(Text, View8) section;
        )
    ),

    ISTRUCT(ININode,
        FIELDS(
            MODULE_TYPE(Parsing, INIEntry) entry;
            struct MODULE_ITYPE(Parsing, ININode) *next;
        )
    ),

    STRUCT(INIDocument,
        FIELDS(
            MODULE_ITYPE(Parsing, ININode) *first;
            MODULE_ITYPE(Parsing, ININode) *last;
            size_t count;
        )
    ),

    PACKAGE(INI,
        OPERATION(ReaderCreate,
                  (const char *source, size_t size,
                   MODULE_TYPE(Parsing, INIReader) *outReader,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Next,
                  (MODULE_TYPE(Parsing, INIReader) *reader,
                   MODULE_TYPE(Parsing, INIEntry) *outEntry, bool *outEnd)),
        PROCEDURE(Free, (MODULE_TYPE(Parsing, INIDocument) *document)),
        OPERATION(Parse,
                  (const char *source, size_t size,
                   MODULE_TYPE(Parsing, INIDocument) *outDocument,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Get,
                  (const MODULE_TYPE(Parsing, INIDocument) *document,
                   const char *section, const char *key,
                   MODULE_TYPE(Text, View8) *outValue)),
        OPERATION(Set,
                  (MODULE_TYPE(Parsing, INIDocument) *document,
                   const char *section, const char *key, const char *value)),
        OPERATION(Remove,
                  (MODULE_TYPE(Parsing, INIDocument) *document,
                   const char *section, const char *key)),
        OPERATION(Write,
                  (const MODULE_TYPE(Parsing, INIDocument) *document,
                   char *buffer, size_t capacity, size_t *outSize))
    )
));

#include "Impl/INI.impl"

/* EOF */
