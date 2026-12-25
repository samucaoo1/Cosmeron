#pragma once

#include "../Impl/Common.inc"
#include "../Hex/Hex.h"
#include "../../Text/View/View.h"

/* ========================================================================== */
/* URIPercentMode X-Macro Table                                               */
/* ========================================================================== */

#define ENCODING_URI_PERCENT_MODE_COL_NAME(NAME, VALUE) NAME
#define ENCODING_URI_PERCENT_MODE_COL_VALUE(NAME, VALUE) VALUE
#define ENCODING_URI_PERCENT_MODE_GET(FIELD, ROW)                              \
  PP_OP_CAT2(ENCODING_URI_PERCENT_MODE_COL_, FIELD) ROW

#define ENCODING_URI_PERCENT_MODE_TABLE(X)                                     \
  X((COMPONENT, 0))                                                            \
  X((PATH, 1))                                                                 \
  X((QUERY, 2))                                                                \
  X((FORM, 3))

/* ========================================================================== */
/* Struct & Package Declaration: Encoding_TURI & Encoding_URI                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Encoding,
    ENUM_EX(URIPercentMode, ENCODING_URI_PERCENT_MODE_TABLE, QUALIFIED),

    STRUCT(URI,
        FIELDS(
            MODULE_TYPE(Text, View8) scheme;
            MODULE_TYPE(Text, View8) userInfo;
            MODULE_TYPE(Text, View8) host;
            MODULE_TYPE(Text, View8) port;
            MODULE_TYPE(Text, View8) path;
            MODULE_TYPE(Text, View8) query;
            MODULE_TYPE(Text, View8) fragment;
            uint16_t portNumber;
            bool hasScheme;
            bool hasAuthority;
            bool hasUserInfo;
            bool hasPort;
            bool hasQuery;
            bool hasFragment;
            bool isIPv6Host;
        )
    ),

    PACKAGE(URI,
        OPERATION(Parse,
                  (MODULE_TYPE(Text, View8) input,
                   MODULE_TYPE(Encoding, URI) *outUri)),
        OPERATION(Format,
                  (const MODULE_TYPE(Encoding, URI) *uri,
                   char *destination, size_t destinationCapacity,
                   size_t *outSize)),
        PREDICATE(IsValid, (MODULE_TYPE(Text, View8) input)),

        VARIANT(Percent,
            OPERATION(EncodedSize,
                      (MODULE_ENUM(Encoding, URIPercentMode) mode,
                       const void *source, size_t sourceSize,
                       size_t *outSize)),
            OPERATION(Encode,
                      (MODULE_ENUM(Encoding, URIPercentMode) mode,
                       const void *source, size_t sourceSize,
                       char *destination, size_t destinationCapacity,
                       size_t *outSize)),
            OPERATION(Decode,
                      (MODULE_ENUM(Encoding, URIPercentMode) mode,
                       const char *source, size_t sourceSize,
                       void *destination, size_t destinationCapacity,
                       size_t *outSize))
        )
    )
));

#include "Impl/URI.impl"

/* EOF */
