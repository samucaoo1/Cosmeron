#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* X-Macro Tables (Decoupled Row-Tuple Pattern)                               */
/* ========================================================================== */

#define PARSING_XML_KIND_COL_NAME(NAME, VALUE) NAME
#define PARSING_XML_KIND_COL_VALUE(NAME, VALUE) VALUE
#define PARSING_XML_KIND_GET(FIELD, ROW)                                       \
  PP_OP_CAT2(PARSING_XML_KIND_COL_, FIELD) ROW

#define PARSING_XML_KIND_TABLE(X)                                              \
  X((BEGIN, 0))                                                                \
  X((ATTRIBUTE, 1))                                                            \
  X((TEXT, 2))                                                                 \
  X((END, 3))                                                                  \
  X((COMMENT, 4))                                                              \
  X((CDATA, 5))                                                                \
  X((PI, 6))

/* ========================================================================== */
/* Enum, Structs & Package Declaration: Parsing_XML                           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Parsing,
    ENUM_EX(XMLKind, PARSING_XML_KIND_TABLE, QUALIFIED),

    STRUCT(XMLEvent,
        FIELDS(
            MODULE_ENUM(Parsing, XMLKind) kind;
            MODULE_TYPE(Text, View8) name;
            MODULE_TYPE(Text, View8) text;
            size_t depth;
        )
    ),

    STRUCT(XMLReader,
        FIELDS(
            MODULE_ITYPE(Parsing, Cursor) cursor;
            MODULE_TYPE(Text, View8)
                stack[MODULE_CONST(Parsing, Limit, DEFAULT_DEPTH)];
            size_t depth;
            size_t attributeStart;
            bool inTag;
            bool rootSeen;
            bool rootClosed;
        )
    ),

    STRUCT(XMLDocument,
        FIELDS(
            MODULE_TYPE(Parsing, XMLEvent) *events;
            size_t eventCount;
            size_t eventCapacity;
        )
    ),

    PACKAGE(XML,
        OPERATION(ReaderCreate,
                  (const char *source, size_t size,
                   MODULE_TYPE(Parsing, XMLReader) *outReader,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Next,
                  (MODULE_TYPE(Parsing, XMLReader) *reader,
                   MODULE_TYPE(Parsing, XMLEvent) *outEvent, bool *outEnd)),
        OPERATION(TextWrite,
                  (const MODULE_TYPE(Parsing, XMLEvent) *event, char *buffer,
                   size_t capacity, size_t *outSize)),
        PROCEDURE(Free, (MODULE_TYPE(Parsing, XMLDocument) *document)),
        OPERATION(Parse,
                  (const char *source, size_t size,
                   MODULE_TYPE(Parsing, XMLDocument) *outDocument,
                   MODULE_TYPE(Parsing, Diagnostic) *diagnostic)),
        OPERATION(Attribute,
                  (const MODULE_TYPE(Parsing, XMLDocument) *document,
                   size_t elementIndex, const char *name,
                   MODULE_TYPE(Text, View8) *outValue)),
        OPERATION(SetAttribute,
                  (MODULE_TYPE(Parsing, XMLDocument) *document,
                   size_t elementIndex, const char *name,
                   MODULE_TYPE(Text, View8) value)),
        OPERATION(Write,
                  (const MODULE_TYPE(Parsing, XMLDocument) *document,
                   char *buffer, size_t capacity, size_t *outSize))
    )
));

#include "Impl/XML.impl"

/* EOF */
