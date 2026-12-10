#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Error X-Macro Table (Row-Tuple Pattern)                                    */
/* ========================================================================== */

#define NETWORK_ERROR_COL_NAME(NAME, VALUE) NAME
#define NETWORK_ERROR_COL_VALUE(NAME, VALUE) VALUE
#define NETWORK_ERROR_GET(FIELD, ROW)                                          \
  PP_OP_CAT2(NETWORK_ERROR_COL_, FIELD) ROW

#define NETWORK_ERROR_TABLE(X)                                                 \
  X((NONE, 0))                                                                 \
  X((TIMEOUT, 1))                                                              \
  X((WOULD_BLOCK, 2))                                                          \
  X((CONNECTION_REFUSED, 3))                                                   \
  X((CONNECTION_RESET, 4))                                                     \
  X((CONNECTION_CLOSED, 5))                                                    \
  X((CONNECTION_ABORTED, 6))                                                   \
  X((NOT_CONNECTED, 7))                                                        \
  X((ALREADY_CONNECTED, 8))                                                    \
  X((RESOLVE_HOST_NOT_FOUND, 9))                                               \
  X((HOST_UNREACHABLE, 10))                                                    \
  X((NETWORK_UNREACHABLE, 11))                                                 \
  X((ADDRESS_INVALID, 12))                                                     \
  X((ADDRESS_IN_USE, 13))                                                      \
  X((ADDRESS_UNAVAILABLE, 14))                                                 \
  X((PERMISSION_DENIED, 15))                                                   \
  X((RESOURCE_EXHAUSTED, 16))                                                  \
  X((PROTOCOL_UNSUPPORTED, 17))                                                \
  X((ADDRESS_FAMILY_UNSUPPORTED, 18))                                          \
  X((MESSAGE_TOO_LARGE, 19))                                                   \
  X((UNKNOWN, 20))

/* ========================================================================== */
/* Enum & Shared Error Publisher                                              */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    ENUM_EX(Error, NETWORK_ERROR_TABLE, QUALIFIED),

    INTERNAL(
        FUNCTION_INLINE(OPSTATUS, PublishError,
                        (MODULE_ENUM(Network, Error) *outError,
                         MODULE_ENUM(Network, Error) domainError,
                         OPSTATUS status), {
          if (outError != NULL) {
            *outError = domainError;
          }
          return status;
        }),

        FUNCTION_INLINE(OPSTATUS, PublishSuccess,
                        (MODULE_ENUM(Network, Error) *outError), {
          return MODULE_IFUNC(Network, PublishError)(
              outError, MODULE_CONST(Network, Error, NONE),
              STATUS_CONST(SUCCESS));
        }),

        FUNCTION_INLINE(OPSTATUS, PublishInvalid,
                        (MODULE_ENUM(Network, Error) *outError), {
          return MODULE_IFUNC(Network, PublishError)(
              outError, MODULE_CONST(Network, Error, NONE),
              STATUS_CONST(INVALID_ARGUMENT));
        }),

        FUNCTION_INLINE(OPSTATUS, PublishUnsupported,
                        (MODULE_ENUM(Network, Error) *outError), {
          return MODULE_IFUNC(Network, PublishError)(
              outError, MODULE_CONST(Network, Error, UNKNOWN),
              STATUS_CONST(NOT_SUPPORTED));
        })
    )
));

static inline OPSTATUS MODULE_IFUNC(Network, RequireNative)(
    MODULE_ENUM(Network, Error) *outError) {
#if COSMERON_NETWORK_HAS_NATIVE_SOCKETS
  (void)outError;
  return STATUS_CONST(SUCCESS);
#else
  return MODULE_IFUNC(Network, PublishUnsupported)(outError);
#endif
}

/* EOF */
