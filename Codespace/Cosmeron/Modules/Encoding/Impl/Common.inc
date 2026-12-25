#pragma once

#include "../../../Core/Algorithm/Comparison.h"
#include "../../../Core/Condition/Status.h"
#include "../../../Core/Module/Module.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(ENCODING_DISABLE_FUNCTION_TABLE) &&                                \
    !defined(COSMERON_DISABLE_FT_Encoding)
#define COSMERON_DISABLE_FT_Encoding 1
#endif
#if defined(ENCODING_HEX_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Encoding_Hex)
#define COSMERON_DISABLE_FT_Encoding_Hex 1
#endif
#if defined(ENCODING_BASE64_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Encoding_Base64)
#define COSMERON_DISABLE_FT_Encoding_Base64 1
#endif
#if defined(ENCODING_BASE32_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Encoding_Base32)
#define COSMERON_DISABLE_FT_Encoding_Base32 1
#endif
#if defined(ENCODING_URI_DISABLE_FUNCTION_TABLE) &&                            \
    !defined(COSMERON_DISABLE_FT_Encoding_URI)
#define COSMERON_DISABLE_FT_Encoding_URI 1
#endif
#if defined(ENCODING_UUID_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Encoding_UUID)
#define COSMERON_DISABLE_FT_Encoding_UUID 1
#endif
#if defined(ENCODING_ULID_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Encoding_ULID)
#define COSMERON_DISABLE_FT_Encoding_ULID 1
#endif
#if defined(ENCODING_WIRE_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Encoding_Wire)
#define COSMERON_DISABLE_FT_Encoding_Wire 1
#endif
#if defined(ENCODING_CBOR_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Encoding_CBOR)
#define COSMERON_DISABLE_FT_Encoding_CBOR 1
#endif

/* ========================================================================== */
/* Internal Constants Table                                                   */
/* ========================================================================== */

#define ENCODING_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define ENCODING_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define ENCODING_INTERNAL_CONST_GET(FIELD, ROW)                                \
  PP_OP_CAT2(ENCODING_INTERNAL_CONST_COL_, FIELD) ROW

#define ENCODING_INTERNAL_CONST_TABLE(X)                                       \
  X((HEX_RADIX, 16))                                                           \
  X((BYTE_BITS, 8))                                                            \
  X((BYTE_MASK, 0xFF))                                                         \
  X((NIBBLE_BITS, 4))                                                          \
  X((NIBBLE_MASK, 0x0F))                                                       \
  X((INVALID_DIGIT, 0xFF))

/* ========================================================================== */
/* Shared Internal Infrastructure                                             */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Encoding,
    INTERNAL(
        ENUM(Const, ENCODING_INTERNAL_CONST_TABLE),

        FUNCTION_INLINE(char, HexCharLower, (uint8_t nibble), {
          static const char digits[17] = "0123456789abcdef";
          return digits[nibble & (uint8_t)CNS(Encoding, Internal, NIBBLE_MASK)];
        }),

        FUNCTION_INLINE(char, HexCharUpper, (uint8_t nibble), {
          static const char digits[17] = "0123456789ABCDEF";
          return digits[nibble & (uint8_t)CNS(Encoding, Internal, NIBBLE_MASK)];
        }),

        FUNCTION_INLINE(uint8_t, HexNibbleValue, (char ch), {
          if (ch >= '0' && ch <= '9') {
            return (uint8_t)(ch - '0');
          }
          if (ch >= 'a' && ch <= 'f') {
            return (uint8_t)(10 + (ch - 'a'));
          }
          if (ch >= 'A' && ch <= 'F') {
            return (uint8_t)(10 + (ch - 'A'));
          }
          return (uint8_t)CNS(Encoding, Internal, INVALID_DIGIT);
        }),

        FUNCTION_INLINE(CMPOUT, CompareBytes,
                        (const uint8_t *left, const uint8_t *right,
                         size_t size), {
          for (size_t i = 0U; i < size; ++i) {
            if (left[i] < right[i]) {
              return COMPARISON_CONST(LOWER);
            }
            if (left[i] > right[i]) {
              return COMPARISON_CONST(HIGHER);
            }
          }
          return COMPARISON_CONST(EQUAL);
        })
    )
));

/* EOF */
