#pragma once

#include "Impl/Common.inc"

#include "ByteTag.def"

/* Standard Width Instantiations */
TEMPLATE_INSTANTIATE_TABLE(Type, ByteTag, TYPE_BYTETAG_TYPE_TABLE);

/* ========================================================================== */
/* Compile-Time Byte Packing (2, 4, or 8 bytes) & Runtime Inline Functions    */
/* ========================================================================== */

#define COSMERON_MACRO_INTERNAL_PACK_BYTES_2(a, b)                             \
  ((uint16_t)(((uint16_t)(uint8_t)(a) << CNS(Bit, Internal, SHIFT_8)) |        \
              ((uint16_t)(uint8_t)(b))))

#define COSMERON_MACRO_INTERNAL_PACK_BYTES_4(a, b, c, d)                       \
  ((uint32_t)(((uint32_t)(uint8_t)(a) << CNS(Bit, Internal, SHIFT_24)) |       \
              ((uint32_t)(uint8_t)(b) << CNS(Bit, Internal, SHIFT_16)) |       \
              ((uint32_t)(uint8_t)(c) << CNS(Bit, Internal, SHIFT_8)) |        \
              ((uint32_t)(uint8_t)(d))))

#define COSMERON_MACRO_INTERNAL_PACK_BYTES_8(a, b, c, d, e, f, g, h)           \
  ((uint64_t)(((uint64_t)(uint8_t)(a) << CNS(Bit, Internal, SHIFT_56)) |       \
              ((uint64_t)(uint8_t)(b) << CNS(Bit, Internal, SHIFT_48)) |       \
              ((uint64_t)(uint8_t)(c) << CNS(Bit, Internal, SHIFT_40)) |       \
              ((uint64_t)(uint8_t)(d) << CNS(Bit, Internal, SHIFT_32)) |       \
              ((uint64_t)(uint8_t)(e) << CNS(Bit, Internal, SHIFT_24)) |       \
              ((uint64_t)(uint8_t)(f) << CNS(Bit, Internal, SHIFT_16)) |       \
              ((uint64_t)(uint8_t)(g) << CNS(Bit, Internal, SHIFT_8)) |        \
              ((uint64_t)(uint8_t)(h))))

#define COSMERON_PACK_BYTES(...)                                               \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_PACK_BYTES_, PP_ARG_COUNT(__VA_ARGS__))(  \
      __VA_ARGS__)

COSMERON_PROTECTED(MODULE(
    DOMAIN(Core), Type,
    PACKAGE(
        ByteTag,
        FUNCTION_INLINE(uint16_t, Pack16, (uint8_t a, uint8_t b), {
          return COSMERON_PACK_BYTES(a, b);
        }),
        FUNCTION_INLINE(uint32_t, Pack32,
                        (uint8_t a, uint8_t b, uint8_t c, uint8_t d), {
                          return COSMERON_PACK_BYTES(a, b, c, d);
                        }),
        FUNCTION_INLINE(uint64_t, Pack64,
                        (uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e,
                         uint8_t f, uint8_t g, uint8_t h), {
                          return COSMERON_PACK_BYTES(a, b, c, d, e, f, g, h);
                        }))));

/* EOF */
