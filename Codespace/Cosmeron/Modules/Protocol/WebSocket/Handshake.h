#pragma once

#include "../HTTP/Message.h"
#include "../HTTP/Writer.h"
#include "../../Encoding/Base64/Base64.h"
#include "../../Security/Crypto/SHA1.h"
#include "../../Random/Distribution/Distribution.h"

/* ========================================================================== */
/* Package Declaration: Protocol_WsHandshake (RFC 6455)                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    PACKAGE(WsHandshake,
        OPERATION(GenerateKey,
                  (MODULE_TYPE(Random, Source) *rng, char outKey[25])),
        OPERATION(ComputeAccept,
                  (MODULE_TYPE(Text, View8) clientKey, char outAccept[29])),
        OPERATION(BuildClientRequest,
                  (MODULE_TYPE(Text, View8) host,
                   MODULE_TYPE(Text, View8) target,
                   MODULE_TYPE(Text, View8) key,
                   const MODULE_TYPE(Protocol, HttpHeaders) *extraHeaders,
                   char *dst, size_t capacity, size_t *outWritten)),
        OPERATION(ValidateServerResponse,
                  (const MODULE_TYPE(Protocol, HttpResponseHead) *responseHead,
                   const MODULE_TYPE(Protocol, HttpHeaders) *headers,
                   MODULE_TYPE(Text, View8) expectedKey)),
        OPERATION(ValidateClientRequest,
                  (const MODULE_TYPE(Protocol, HttpRequestHead) *requestHead,
                   const MODULE_TYPE(Protocol, HttpHeaders) *headers,
                   MODULE_TYPE(Text, View8) *outClientKey)),
        OPERATION(BuildServerResponse,
                  (MODULE_TYPE(Text, View8) clientKey,
                   const MODULE_TYPE(Protocol, HttpHeaders) *extraHeaders,
                   char *dst, size_t capacity, size_t *outWritten))
    )
));

#include "Impl/Handshake.impl"

/* EOF */
