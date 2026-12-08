#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Structs & Package Declaration: Parsing_CSV                                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Parsing,
    STRUCT(CSVField,
        FIELDS(
            MODULE_TYPE(Text, View8) text;
            bool quoted;
            bool recordEnd;
            size_t recordIndex;
            size_t fieldIndex;
        )
    ),

    STRUCT(CSVReader,
        FIELDS(
            MODULE_ITYPE(Parsing, Cursor) cursor;
            char delimiter;
            size_t recordIndex;
            size_t fieldIndex;
            bool pendingEmpty;
        )
    ),

    STRUCT(CSVRecord,
        FIELDS(
            MODULE_TYPE(Text, View8) *fields;
            size_t count;
        )
    ),

    STRUCT(CSVDocument,
        FIELDS(
            MODULE_TYPE(Parsing, CSVRecord) *records;
            size_t recordCount;
            size_t recordCapacity;
            char delimiter;
        )
    ),

    PACKAGE(CSV,
        OPERATION(ReaderCreate,
                  (const char *source, size_t size, char delimiter,
                   MODULE_TYPE(Parsing, CSVReader) *outReader,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Next,
                  (MODULE_TYPE(Parsing, CSVReader) *reader,
                   MODULE_TYPE(Parsing, CSVField) *outField, bool *outEnd)),
        OPERATION(FieldWrite,
                  (const MODULE_TYPE(Parsing, CSVField) *field, char *buffer,
                   size_t capacity, size_t *outSize)),
        PROCEDURE(Free, (MODULE_TYPE(Parsing, CSVDocument) *document)),
        OPERATION(Parse,
                  (const char *source, size_t size, char delimiter,
                   MODULE_TYPE(Parsing, CSVDocument) *outDocument,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Field,
                  (const MODULE_TYPE(Parsing, CSVRecord) *record, size_t index,
                   MODULE_TYPE(Text, View8) *outValue)),
        OPERATION(Set,
                  (MODULE_TYPE(Parsing, CSVDocument) *document,
                   size_t recordIndex, size_t fieldIndex,
                   MODULE_TYPE(Text, View8) value)),
        OPERATION(Write,
                  (const MODULE_TYPE(Parsing, CSVDocument) *document,
                   char *buffer, size_t capacity, size_t *outSize))
    )
));

#include "Impl/CSV.impl"

/* EOF */
