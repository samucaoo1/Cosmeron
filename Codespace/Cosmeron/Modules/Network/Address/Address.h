#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* AddressType X-Macro Table (Row-Tuple Pattern)                              */
/* ========================================================================== */

#define NETWORK_ADDRESS_TYPE_COL_NAME(NAME, VALUE) NAME
#define NETWORK_ADDRESS_TYPE_COL_VALUE(NAME, VALUE) VALUE
#define NETWORK_ADDRESS_TYPE_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(NETWORK_ADDRESS_TYPE_COL_, FIELD) ROW

#define NETWORK_ADDRESS_TYPE_TABLE(X)                                          \
  X((IPV4, 0))                                                                 \
  X((IPV6, 1))

/* ========================================================================== */
/* Address & Endpoint Structs and Package                                     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    ENUM_EX(AddressType, NETWORK_ADDRESS_TYPE_TABLE, QUALIFIED),

    STRUCT(Address,
        FIELDS(
            MODULE_ENUM(Network, AddressType) type;
            union {
              uint8_t ipv4[4];
              uint8_t ipv6[16];
            } bytes;
        )
    ),

    STRUCT(Endpoint,
        FIELDS(
            MODULE_TYPE(Network, Address) address;
            uint16_t port;
        )
    ),

    PACKAGE(Address,
        SPACE(IPv4,
            PROCEDURE_INLINE(Create,
                             (MODULE_TYPE(Network, Address) *address,
                              uint8_t a, uint8_t b, uint8_t c, uint8_t d), {
              if (address == NULL) {
                return;
              }
              address->type = MODULE_CONST(Network, AddressType, IPV4);
              address->bytes.ipv4[0] = a;
              address->bytes.ipv4[1] = b;
              address->bytes.ipv4[2] = c;
              address->bytes.ipv4[3] = d;
            }),

            PROCEDURE_INLINE(Any, (MODULE_TYPE(Network, Address) *address), {
              MODULE_FUNC(Network, Address, IPv4, Create)(address, 0U, 0U, 0U,
                                                          0U);
            }),

            PROCEDURE_INLINE(Loopback,
                             (MODULE_TYPE(Network, Address) *address), {
              MODULE_FUNC(Network, Address, IPv4, Create)(address, 127U, 0U, 0U,
                                                          1U);
            })
        ),

        SPACE(IPv6,
            PROCEDURE_INLINE(Create,
                             (MODULE_TYPE(Network, Address) *address,
                              const uint8_t bytes[16]), {
              if (address == NULL || bytes == NULL) {
                return;
              }
              address->type = MODULE_CONST(Network, AddressType, IPV6);
              memcpy(address->bytes.ipv6, bytes, 16U);
            }),

            PROCEDURE_INLINE(Any, (MODULE_TYPE(Network, Address) *address), {
              if (address == NULL) {
                return;
              }
              address->type = MODULE_CONST(Network, AddressType, IPV6);
              memset(address->bytes.ipv6, 0, sizeof(address->bytes.ipv6));
            }),

            PROCEDURE_INLINE(Loopback,
                             (MODULE_TYPE(Network, Address) *address), {
              if (address == NULL) {
                return;
              }
              MODULE_FUNC(Network, Address, IPv6, Any)(address);
              address->bytes.ipv6[15] = 1U;
            })
        ),

        PREDICATE_INLINE(Equal,
                         (const MODULE_TYPE(Network, Address) *left,
                          const MODULE_TYPE(Network, Address) *right), {
          if (left == NULL || right == NULL) {
            return false;
          }
          if (left->type != right->type) {
            return false;
          }
          return left->type == MODULE_CONST(Network, AddressType, IPV4)
                     ? memcmp(left->bytes.ipv4, right->bytes.ipv4, 4U) == 0
                     : memcmp(left->bytes.ipv6, right->bytes.ipv6, 16U) == 0;
        }),

        SPACE(Endpoint,
            PROCEDURE_INLINE(Create,
                             (MODULE_TYPE(Network, Endpoint) *endpoint,
                              const MODULE_TYPE(Network, Address) *address,
                              uint16_t port), {
              if (endpoint == NULL || address == NULL) {
                return;
              }
              endpoint->address = *address;
              endpoint->port = port;
            }),

            PREDICATE_INLINE(Equal,
                             (const MODULE_TYPE(Network, Endpoint) *left,
                              const MODULE_TYPE(Network, Endpoint) *right), {
              if (left == NULL || right == NULL) {
                return false;
              }
              return left->port == right->port &&
                     MODULE_FUNC(Network, Address, Equal)(&left->address,
                                                          &right->address);
            }),

            OPERATION(Parse,
                      (const char *text,
                       MODULE_TYPE(Network, Endpoint) *outEndpoint)),

            OPERATION(Format,
                      (const MODULE_TYPE(Network, Endpoint) *endpoint,
                       char *outBuffer, size_t capacity, size_t *outLength))
        ),

        OPERATION(Parse,
                  (const char *text, MODULE_TYPE(Network, Address) *outAddress)),

        OPERATION(Format,
                  (const MODULE_TYPE(Network, Address) *address,
                   char *outBuffer, size_t capacity, size_t *outLength))
    )
));

#include "Impl/Address.impl"

/* EOF */
