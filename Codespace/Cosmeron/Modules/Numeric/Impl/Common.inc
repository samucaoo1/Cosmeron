#pragma once

#if defined(NUMERIC_DISABLE_FUNCTION_TABLE) &&                                 \
    !defined(COSMERON_DISABLE_FT_Numeric)
#define COSMERON_DISABLE_FT_Numeric 1
#endif

#include "../../../Core/Algorithm/Comparison.h"
#include "../../../Core/Condition/Status.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Operations.h"

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ==========================================================================
 * Numeric Instantiation Tables (Row-Tuple Pattern)
 * ========================================================================== */

#define NUMERIC_WIDTH_TABLE(X)                                                 \
  X((128, uint64_t))                                                           \
  X((256, uint64_t))                                                           \
  X((512, uint64_t))                                                           \
  X((1024, uint64_t))

#define NUMERIC_COMPLEX_TYPE_TABLE(X)                                          \
  X((Float32, float))                                                          \
  X((Float64, double))                                                         \
  X((Float128, long double))

#define NUMERIC_FIXED_TYPE_TABLE(X)                                            \
  X((Q8_8, int16_t, int32_t, 8))                                               \
  X((Q16_16, int32_t, int64_t, 16))

#define NUMERIC_RATIONAL_TYPE_TABLE(X)                                         \
  X((Int32, int32_t))                                                          \
  X((Int64, int64_t))

#define NUMERIC_ROUNDING_COL_NAME(NAME, VALUE) NAME
#define NUMERIC_ROUNDING_COL_VALUE(NAME, VALUE) VALUE
#define NUMERIC_ROUNDING_GET(FIELD, ROW)                                       \
  PP_OP_CAT2(NUMERIC_ROUNDING_COL_, FIELD) ROW

#define NUMERIC_ROUNDING_TABLE(X)                                              \
  X((HALF_EVEN, 0))                                                            \
  X((HALF_UP, 1))                                                              \
  X((TRUNC, 2))                                                                \
  X((FLOOR, 3))                                                                \
  X((CEIL, 4))

#define NUMERIC_CONFIG_COL_NAME(NAME, VALUE) NAME
#define NUMERIC_CONFIG_COL_VALUE(NAME, VALUE) VALUE
#define NUMERIC_CONFIG_GET(FIELD, ROW)                                         \
  PP_OP_CAT2(NUMERIC_CONFIG_COL_, FIELD) ROW

#define NUMERIC_CONFIG_TABLE(X)                                                \
  X((BITS_PER_BYTE, 8U))                                                       \
  X((U32_BITS, 32U))                                                           \
  X((U64_BITS, 64U))                                                           \
  X((MIN_BASE, 2U))                                                            \
  X((DEFAULT_BASE, 10U))                                                       \
  X((MAX_BASE, 36U))                                                           \
  X((DECIMAL_HALF_DIGIT, 5U))                                                  \
  X((DECIMAL_CHUNK_DIGITS, 9U))                                                \
  X((DECIMAL_CHUNK_POW10, 1000000000U))                                        \
  X((MAX_SQRT_ITERATIONS, 64U))

/* ==========================================================================
 * Shared Multi-Limb Internal Infrastructure (Zero FunctionTable Overhead)
 * ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Numeric,
  ENUM_EX(RoundingMode, NUMERIC_ROUNDING_TABLE, QUALIFIED),
  INTERNAL(
    ENUM_EX(Config, NUMERIC_CONFIG_TABLE, PLAIN)
  )
));

COSMERON_PROTECTED(MODULE_IMPLEMENT(DOMAIN(Modules), Numeric,
  INTERNAL(
    FUNCTION(uint64_t, Gcd64, (int64_t a, int64_t b), {
      uint64_t ua = a < 0 ? (uint64_t)0U - (uint64_t)a : (uint64_t)a;
      uint64_t ub = b < 0 ? (uint64_t)0U - (uint64_t)b : (uint64_t)b;
      while (ub != 0U) {
        const uint64_t t = ua % ub;
        ua = ub;
        ub = t;
      }
      return ua == 0U ? 1U : ua;
    }),

    PROCEDURE(MulU64Wide,
              (uint64_t a, uint64_t b, uint64_t *outLo, uint64_t *outHi), {
      const uint64_t mask32 = UINT64_C(0xFFFFFFFF);
      const unsigned u32Bits = CNS(Numeric, Internal, U32_BITS);
      const uint64_t aLo = a & mask32;
      const uint64_t aHi = a >> u32Bits;
      const uint64_t bLo = b & mask32;
      const uint64_t bHi = b >> u32Bits;
      const uint64_t p00 = aLo * bLo;
      const uint64_t p01 = aLo * bHi;
      const uint64_t p10 = aHi * bLo;
      const uint64_t p11 = aHi * bHi;
      const uint64_t mid = (p00 >> u32Bits) + (p01 & mask32) + (p10 & mask32);
      *outLo = (p00 & mask32) | ((mid & mask32) << u32Bits);
      *outHi = p11 + (p01 >> u32Bits) + (p10 >> u32Bits) + (mid >> u32Bits);
    }),

    PROCEDURE(LimbClear, (uint64_t *limbs, size_t limbCount), {
      memset(limbs, 0, limbCount * sizeof(uint64_t));
    }),

    PREDICATE(LimbIsZero, (const uint64_t *limbs, size_t limbCount), {
      for (size_t i = 0; i < limbCount; ++i) {
        if (limbs[i] != 0U) {
          return false;
        }
      }
      return true;
    }),

    FUNCTION(CMPOUT, LimbCompare,
             (const uint64_t *left, const uint64_t *right, size_t limbCount), {
      for (size_t i = limbCount; i-- > 0;) {
        if (left[i] < right[i]) {
          return COMPARISON_CONST(LOWER);
        }
        if (left[i] > right[i]) {
          return COMPARISON_CONST(HIGHER);
        }
      }
      return COMPARISON_CONST(EQUAL);
    }),

    PREDICATE(LimbEqual,
              (const uint64_t *left, const uint64_t *right, size_t limbCount), {
      for (size_t i = 0; i < limbCount; ++i) {
        if (left[i] != right[i]) {
          return false;
        }
      }
      return true;
    }),

    OPERATION(LimbAdd,
              (uint64_t *limbs, const uint64_t *source, size_t limbCount), {
      unsigned char carry = 0U;
      for (size_t i = 0; i < limbCount; ++i) {
        const uint64_t left = limbs[i];
        const uint64_t right = source[i];
        const uint64_t sum = left + right;
        const unsigned char c1 = (unsigned char)(sum < left);
        const uint64_t result = sum + (uint64_t)carry;
        const unsigned char c2 = (unsigned char)(carry && result == 0U);
        limbs[i] = result;
        carry = (unsigned char)(c1 | c2);
      }
      if (carry != 0U) {
        return STATUS_CONST(ARITHMETIC_OVERFLOW);
      }
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbSub,
              (uint64_t *limbs, const uint64_t *source, size_t limbCount), {
      unsigned char borrow = 0U;
      for (size_t i = 0; i < limbCount; ++i) {
        const uint64_t left = limbs[i];
        const uint64_t right = source[i];
        const uint64_t difference = left - right;
        const unsigned char b1 = (unsigned char)(left < right);
        const unsigned char b2 = (unsigned char)(borrow && difference == 0U);
        limbs[i] = difference - (uint64_t)borrow;
        borrow = (unsigned char)(b1 | b2);
      }
      if (borrow != 0U) {
        return STATUS_CONST(ARITHMETIC_OVERFLOW);
      }
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbIncrement, (uint64_t *limbs, size_t limbCount), {
      for (size_t i = 0; i < limbCount; ++i) {
        if (++limbs[i] != 0U) {
          return STATUS_CONST(SUCCESS);
        }
      }
      return STATUS_CONST(ARITHMETIC_OVERFLOW);
    }),

    OPERATION(LimbDecrement, (uint64_t *limbs, size_t limbCount), {
      for (size_t i = 0; i < limbCount; ++i) {
        if (limbs[i]-- != 0U) {
          return STATUS_CONST(SUCCESS);
        }
      }
      return STATUS_CONST(ARITHMETIC_OVERFLOW);
    }),

    PROCEDURE(LimbAnd,
              (uint64_t *limbs, const uint64_t *source, size_t limbCount), {
      for (size_t i = 0; i < limbCount; ++i) {
        limbs[i] &= source[i];
      }
    }),

    PROCEDURE(LimbOr,
              (uint64_t *limbs, const uint64_t *source, size_t limbCount), {
      for (size_t i = 0; i < limbCount; ++i) {
        limbs[i] |= source[i];
      }
    }),

    PROCEDURE(LimbXor,
              (uint64_t *limbs, const uint64_t *source, size_t limbCount), {
      for (size_t i = 0; i < limbCount; ++i) {
        limbs[i] ^= source[i];
      }
    }),

    PROCEDURE(LimbNot, (uint64_t *limbs, size_t limbCount), {
      for (size_t i = 0; i < limbCount; ++i) {
        limbs[i] = ~limbs[i];
      }
    }),

    PROCEDURE(LimbShiftLeft,
              (uint64_t *limbs, size_t limbCount, unsigned bitCount), {
      const size_t bitsPerLimb = sizeof(uint64_t) * (size_t)CHAR_BIT;
      const size_t totalBitCapacity = limbCount * bitsPerLimb;
      if ((size_t)bitCount >= totalBitCapacity) {
        MODULE_IFUNC(Numeric, LimbClear)(limbs, limbCount);
        return;
      }
      const size_t wholeLimbShift = (size_t)bitCount / bitsPerLimb;
      const size_t intraLimbShift = (size_t)bitCount % bitsPerLimb;
      if (wholeLimbShift > 0U) {
        for (size_t i = limbCount; i-- > wholeLimbShift;) {
          limbs[i] = limbs[i - wholeLimbShift];
        }
        memset(limbs, 0, wholeLimbShift * sizeof(uint64_t));
      }
      if (intraLimbShift > 0U) {
        for (size_t i = limbCount; i-- > 1U;) {
          limbs[i] = (limbs[i] << intraLimbShift) |
                     (limbs[i - 1U] >> (bitsPerLimb - intraLimbShift));
        }
        limbs[0] <<= intraLimbShift;
      }
    }),

    PROCEDURE(LimbShiftRight,
              (uint64_t *limbs, size_t limbCount, unsigned bitCount), {
      const size_t bitsPerLimb = sizeof(uint64_t) * (size_t)CHAR_BIT;
      const size_t totalBitCapacity = limbCount * bitsPerLimb;
      if ((size_t)bitCount >= totalBitCapacity) {
        MODULE_IFUNC(Numeric, LimbClear)(limbs, limbCount);
        return;
      }
      const size_t wholeLimbShift = (size_t)bitCount / bitsPerLimb;
      const size_t intraLimbShift = (size_t)bitCount % bitsPerLimb;
      if (wholeLimbShift > 0U) {
        for (size_t i = 0; i < limbCount - wholeLimbShift; ++i) {
          limbs[i] = limbs[i + wholeLimbShift];
        }
        memset(&limbs[limbCount - wholeLimbShift], 0,
               wholeLimbShift * sizeof(uint64_t));
      }
      if (intraLimbShift > 0U) {
        for (size_t i = 0; i < limbCount - 1U; ++i) {
          limbs[i] = (limbs[i] >> intraLimbShift) |
                     (limbs[i + 1U] << (bitsPerLimb - intraLimbShift));
        }
        limbs[limbCount - 1U] >>= intraLimbShift;
      }
    }),

    OPERATION(LimbRotateLeft,
              (uint64_t *limbs, uint64_t *scratch, size_t limbCount,
               unsigned shift), {
      const size_t totalBits =
          limbCount * sizeof(uint64_t) * (size_t)CHAR_BIT;
      if (totalBits > (size_t)UINT_MAX) {
        return STATUS_CONST(OUT_OF_RANGE);
      }
      const unsigned totalBitsValue = (unsigned)totalBits;
      if (shift == 0U || shift % totalBitsValue == 0U) {
        return STATUS_CONST(SUCCESS);
      }
      shift %= totalBitsValue;
      memcpy(scratch, limbs, limbCount * sizeof(uint64_t));
      MODULE_IFUNC(Numeric, LimbShiftLeft)(limbs, limbCount, shift);
      MODULE_IFUNC(Numeric, LimbShiftRight)(scratch, limbCount,
                                            totalBitsValue - shift);
      for (size_t i = 0; i < limbCount; ++i) {
        limbs[i] |= scratch[i];
      }
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbRotateRight,
              (uint64_t *limbs, uint64_t *scratch, size_t limbCount,
               unsigned shift), {
      const size_t totalBits =
          limbCount * sizeof(uint64_t) * (size_t)CHAR_BIT;
      if (totalBits > (size_t)UINT_MAX) {
        return STATUS_CONST(OUT_OF_RANGE);
      }
      const unsigned totalBitsValue = (unsigned)totalBits;
      if (shift == 0U || shift % totalBitsValue == 0U) {
        return STATUS_CONST(SUCCESS);
      }
      shift %= totalBitsValue;
      memcpy(scratch, limbs, limbCount * sizeof(uint64_t));
      MODULE_IFUNC(Numeric, LimbShiftRight)(limbs, limbCount, shift);
      MODULE_IFUNC(Numeric, LimbShiftLeft)(scratch, limbCount,
                                           totalBitsValue - shift);
      for (size_t i = 0; i < limbCount; ++i) {
        limbs[i] |= scratch[i];
      }
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbBitSet, (uint64_t *limbs, size_t limbCount, uint32_t bit), {
      const size_t bitsPerLimb = sizeof(uint64_t) * (size_t)CHAR_BIT;
      const size_t limbIndex = (size_t)bit / bitsPerLimb;
      const uint8_t intraBit = (uint8_t)((size_t)bit % bitsPerLimb);
      if (limbIndex >= limbCount) {
        return STATUS_CONST(OUT_OF_RANGE);
      }
      limbs[limbIndex] |= (uint64_t)1U << intraBit;
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbBitClear,
              (uint64_t *limbs, size_t limbCount, uint32_t bit), {
      const size_t bitsPerLimb = sizeof(uint64_t) * (size_t)CHAR_BIT;
      const size_t limbIndex = (size_t)bit / bitsPerLimb;
      const uint8_t intraBit = (uint8_t)((size_t)bit % bitsPerLimb);
      if (limbIndex >= limbCount) {
        return STATUS_CONST(OUT_OF_RANGE);
      }
      limbs[limbIndex] &= ~((uint64_t)1U << intraBit);
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbBitCheck,
              (const uint64_t *limbs, size_t limbCount, uint32_t bit,
               bool *outResult), {
      const size_t bitsPerLimb = sizeof(uint64_t) * (size_t)CHAR_BIT;
      const size_t limbIndex = (size_t)bit / bitsPerLimb;
      const uint8_t intraBit = (uint8_t)((size_t)bit % bitsPerLimb);
      if (limbIndex >= limbCount) {
        return STATUS_CONST(OUT_OF_RANGE);
      }
      *outResult = ((limbs[limbIndex] >> intraBit) & (uint64_t)1U) != 0U;
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbMul,
              (uint64_t *limbs, const uint64_t *source, uint64_t *result,
               size_t limbCount), {
      MODULE_IFUNC(Numeric, LimbClear)(result, limbCount);
      for (size_t i = 0U; i < limbCount; ++i) {
        if (limbs[i] == 0U) {
          continue;
        }
        uint64_t carry = 0U;
        for (size_t j = 0U; j < limbCount; ++j) {
          uint64_t prodLo = 0U;
          uint64_t prodHi = 0U;
          MODULE_IFUNC(Numeric, MulU64Wide)(limbs[i], source[j], &prodLo,
                                            &prodHi);
          const size_t dst = i + j;
          if (dst >= limbCount) {
            if (prodLo != 0U || prodHi != 0U || carry != 0U) {
              return STATUS_CONST(ARITHMETIC_OVERFLOW);
            }
            continue;
          }
          const uint64_t sum1 = result[dst] + prodLo;
          const uint64_t c1 = (uint64_t)(sum1 < result[dst]);
          const uint64_t sum2 = sum1 + carry;
          const uint64_t c2 = (uint64_t)(sum2 < sum1);
          result[dst] = sum2;
          carry = prodHi + c1 + c2;
        }
        if (carry != 0U) {
          return STATUS_CONST(ARITHMETIC_OVERFLOW);
        }
      }
      memcpy(limbs, result, limbCount * sizeof(uint64_t));
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbDivMod,
              (const uint64_t *dividend, const uint64_t *divisor,
               uint64_t *outQuotient, uint64_t *outRemainder,
               size_t limbCount), {
      if (MODULE_IFUNC(Numeric, LimbIsZero)(divisor, limbCount)) {
        return STATUS_CONST(DIVISION_BY_ZERO);
      }
      MODULE_IFUNC(Numeric, LimbClear)(outQuotient, limbCount);
      MODULE_IFUNC(Numeric, LimbClear)(outRemainder, limbCount);
      size_t topLimb = limbCount;
      while (topLimb > 0U && dividend[topLimb - 1U] == 0U) {
        --topLimb;
      }
      if (topLimb == 0U) {
        return STATUS_CONST(SUCCESS);
      }
      const size_t bitsPerLimb = sizeof(uint64_t) * (size_t)CHAR_BIT;
      const uint64_t topWord = dividend[topLimb - 1U];
      size_t topBit = bitsPerLimb - 1U;
      while (topBit > 0U && ((topWord >> topBit) & UINT64_C(1)) == 0U) {
        --topBit;
      }
      const size_t totalBits = (topLimb - 1U) * bitsPerLimb + topBit + 1U;
      for (size_t bit = totalBits; bit-- > 0U;) {
        const bool carriedHighBit =
            (outRemainder[limbCount - 1U] >> (bitsPerLimb - 1U)) != 0U;
        MODULE_IFUNC(Numeric, LimbShiftLeft)(outRemainder, limbCount, 1U);
        const size_t limbIndex = bit / bitsPerLimb;
        const size_t bitIndex = bit % bitsPerLimb;
        outRemainder[0] |=
            (dividend[limbIndex] >> bitIndex) & (uint64_t)1U;
        CMPOUT comparison = COMPARISON_CONST(LOWER);
        if (!carriedHighBit) {
          comparison = MODULE_IFUNC(Numeric, LimbCompare)(
              outRemainder, divisor, limbCount);
        }
        if (carriedHighBit || comparison != COMPARISON_CONST(LOWER)) {
          (void)MODULE_IFUNC(Numeric, LimbSub)(outRemainder, divisor,
                                               limbCount);
          outQuotient[limbIndex] |= (uint64_t)1U << bitIndex;
        }
      }
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbDivModU32,
              (uint64_t *limbs, size_t limbCount, uint32_t divisor,
               uint32_t *outRemainder), {
      if (divisor == 0U) {
        return STATUS_CONST(DIVISION_BY_ZERO);
      }
      const uint64_t mask32 = UINT64_C(0xFFFFFFFF);
      const unsigned u32Bits = CNS(Numeric, Internal, U32_BITS);
      uint64_t rem = 0U;
      for (size_t i = limbCount; i-- > 0U;) {
        const uint64_t limb = limbs[i];
        const uint64_t hi = (rem << u32Bits) | (limb >> u32Bits);
        const uint64_t qHi = hi / (uint64_t)divisor;
        rem = hi % (uint64_t)divisor;
        const uint64_t lo = (rem << u32Bits) | (limb & mask32);
        const uint64_t qLo = lo / (uint64_t)divisor;
        rem = lo % (uint64_t)divisor;
        limbs[i] = (qHi << u32Bits) | qLo;
      }
      if (outRemainder) {
        *outRemainder = (uint32_t)rem;
      }
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbToCStringBase,
              (uint64_t *scratch, size_t limbCount, char *buffer,
               size_t bufferSize, unsigned base), {
      if (bufferSize == 0U ||
          base < (unsigned)CNS(Numeric, Internal, MIN_BASE) ||
          base > (unsigned)CNS(Numeric, Internal, MAX_BASE)) {
        return STATUS_CONST(INVALID_ARGUMENT);
      }
      if (MODULE_IFUNC(Numeric, LimbIsZero)(scratch, limbCount)) {
        if (bufferSize < 2U) {
          return STATUS_CONST(OUT_OF_RANGE);
        }
        buffer[0] = '0';
        buffer[1] = '\0';
        return STATUS_CONST(SUCCESS);
      }
      size_t length = 0U;
      while (!MODULE_IFUNC(Numeric, LimbIsZero)(scratch, limbCount)) {
        if (length + 1U >= bufferSize) {
          return STATUS_CONST(OUT_OF_RANGE);
        }
        uint32_t remainder = 0U;
        (void)MODULE_IFUNC(Numeric, LimbDivModU32)(
            scratch, limbCount, (uint32_t)base, &remainder);
        buffer[length++] = (char)(remainder < 10U ? '0' + remainder
                                                  : 'A' + remainder - 10U);
      }
      for (size_t i = 0U; i < length / 2U; ++i) {
        const char tmp = buffer[i];
        buffer[i] = buffer[length - i - 1U];
        buffer[length - i - 1U] = tmp;
      }
      buffer[length] = '\0';
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbMulU32,
              (uint64_t *limbs, size_t limbCount, uint32_t factor), {
      if (factor == 0U) {
        MODULE_IFUNC(Numeric, LimbClear)(limbs, limbCount);
        return STATUS_CONST(SUCCESS);
      }
      if (factor == 1U) {
        return STATUS_CONST(SUCCESS);
      }
      const uint64_t mask32 = UINT64_C(0xFFFFFFFF);
      const unsigned u32Bits = CNS(Numeric, Internal, U32_BITS);
      uint64_t carry = 0U;
      for (size_t i = 0U; i < limbCount; ++i) {
        const uint64_t limb = limbs[i];
        const uint64_t lo = limb & mask32;
        const uint64_t hi = limb >> u32Bits;
        const uint64_t prodLo = lo * (uint64_t)factor + carry;
        const uint64_t prodHi = hi * (uint64_t)factor + (prodLo >> u32Bits);
        limbs[i] = (prodLo & mask32) | ((prodHi & mask32) << u32Bits);
        carry = prodHi >> u32Bits;
      }
      if (carry != 0U) {
        return STATUS_CONST(ARITHMETIC_OVERFLOW);
      }
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbAddU32,
              (uint64_t *limbs, size_t limbCount, uint32_t value), {
      if (value == 0U) {
        return STATUS_CONST(SUCCESS);
      }
      if (limbCount == 0U) {
        return STATUS_CONST(ARITHMETIC_OVERFLOW);
      }
      const uint64_t prev = limbs[0];
      const uint64_t sum = prev + (uint64_t)value;
      limbs[0] = sum;
      if (sum < prev) {
        for (size_t i = 1U; i < limbCount; ++i) {
          if (++limbs[i] != 0U) {
            return STATUS_CONST(SUCCESS);
          }
        }
        return STATUS_CONST(ARITHMETIC_OVERFLOW);
      }
      return STATUS_CONST(SUCCESS);
    }),

    FUNCTION(uint32_t, LimbModU32,
             (const uint64_t *limbs, size_t limbCount, uint32_t divisor), {
      if (divisor == 0U) {
        return 0U;
      }
      const uint64_t mask32 = UINT64_C(0xFFFFFFFF);
      const unsigned u32Bits = CNS(Numeric, Internal, U32_BITS);
      uint64_t rem = 0U;
      for (size_t i = limbCount; i-- > 0U;) {
        const uint64_t limb = limbs[i];
        const uint64_t hi = (rem << u32Bits) | (limb >> u32Bits);
        rem = hi % (uint64_t)divisor;
        const uint64_t lo = (rem << u32Bits) | (limb & mask32);
        rem = lo % (uint64_t)divisor;
      }
      return (uint32_t)rem;
    }),

    OPERATION(LimbMulPow10,
              (uint64_t *limbs, size_t limbCount, uint32_t exp), {
      if (exp == 0U || MODULE_IFUNC(Numeric, LimbIsZero)(limbs, limbCount)) {
        return STATUS_CONST(SUCCESS);
      }
      const uint32_t chunkDigits =
          (uint32_t)CNS(Numeric, Internal, DECIMAL_CHUNK_DIGITS);
      const uint32_t chunkPow10 =
          (uint32_t)CNS(Numeric, Internal, DECIMAL_CHUNK_POW10);
      const uint32_t base = (uint32_t)CNS(Numeric, Internal, DEFAULT_BASE);
      while (exp >= chunkDigits) {
        const OPSTATUS status =
            MODULE_IFUNC(Numeric, LimbMulU32)(limbs, limbCount, chunkPow10);
        if (status != STATUS_CONST(SUCCESS)) {
          return status;
        }
        exp -= chunkDigits;
      }
      if (exp > 0U) {
        uint32_t factor = 1U;
        for (uint32_t i = 0U; i < exp; ++i) {
          factor *= base;
        }
        return MODULE_IFUNC(Numeric, LimbMulU32)(limbs, limbCount, factor);
      }
      return STATUS_CONST(SUCCESS);
    }),

    PREDICATE(DecimalIsValidRoundingMode,
              (MODULE_ENUM(Numeric, RoundingMode) mode), {
      switch (mode) {
      case MODULE_CONST(Numeric, RoundingMode, HALF_EVEN):
      case MODULE_CONST(Numeric, RoundingMode, HALF_UP):
      case MODULE_CONST(Numeric, RoundingMode, TRUNC):
      case MODULE_CONST(Numeric, RoundingMode, FLOOR):
      case MODULE_CONST(Numeric, RoundingMode, CEIL):
        return true;
      default:
        return false;
      }
    }),

    PREDICATE(DecimalShouldRoundUp,
              (bool quotientIsOdd, bool negative, CMPOUT remCmpHalf,
               MODULE_ENUM(Numeric, RoundingMode) mode), {
      switch (mode) {
      case MODULE_CONST(Numeric, RoundingMode, TRUNC):
        return false;
      case MODULE_CONST(Numeric, RoundingMode, FLOOR):
        return negative;
      case MODULE_CONST(Numeric, RoundingMode, CEIL):
        return !negative;
      case MODULE_CONST(Numeric, RoundingMode, HALF_UP):
        return remCmpHalf != COMPARISON_CONST(LOWER);
      case MODULE_CONST(Numeric, RoundingMode, HALF_EVEN):
        return remCmpHalf == COMPARISON_CONST(HIGHER) ||
               (remCmpHalf == COMPARISON_CONST(EQUAL) && quotientIsOdd);
      default:
        return false;
      }
    }),

    OPERATION(DecimalDivPow10Rounded,
              (uint64_t *limbs, size_t limbCount, uint32_t exp, bool negative,
               MODULE_ENUM(Numeric, RoundingMode) mode), {
      if (!MODULE_IFUNC(Numeric, DecimalIsValidRoundingMode)(mode)) {
        return STATUS_CONST(INVALID_ARGUMENT);
      }
      if (exp == 0U || MODULE_IFUNC(Numeric, LimbIsZero)(limbs, limbCount)) {
        return STATUS_CONST(SUCCESS);
      }
      const uint32_t base = (uint32_t)CNS(Numeric, Internal, DEFAULT_BASE);
      const uint32_t halfDigit =
          (uint32_t)CNS(Numeric, Internal, DECIMAL_HALF_DIGIT);
      bool stickyNonZero = false;
      for (uint32_t i = 0U; i + 1U < exp; ++i) {
        uint32_t rem = 0U;
        (void)MODULE_IFUNC(Numeric, LimbDivModU32)(limbs, limbCount, base,
                                                   &rem);
        if (rem != 0U) {
          stickyNonZero = true;
        }
        if (MODULE_IFUNC(Numeric, LimbIsZero)(limbs, limbCount)) {
          break;
        }
      }
      uint32_t lastDigit = 0U;
      (void)MODULE_IFUNC(Numeric, LimbDivModU32)(limbs, limbCount, base,
                                                 &lastDigit);
      if (lastDigit == 0U && !stickyNonZero) {
        return STATUS_CONST(SUCCESS);
      }
      CMPOUT remCmpHalf = COMPARISON_CONST(LOWER);
      if (lastDigit > halfDigit ||
          (lastDigit == halfDigit && stickyNonZero)) {
        remCmpHalf = COMPARISON_CONST(HIGHER);
      } else if (lastDigit == halfDigit) {
        remCmpHalf = COMPARISON_CONST(EQUAL);
      }
      const bool quotientIsOdd = (limbs[0] & UINT64_C(1)) != 0U;
      if (MODULE_IFUNC(Numeric, DecimalShouldRoundUp)(
              quotientIsOdd, negative, remCmpHalf, mode)) {
        return MODULE_IFUNC(Numeric, LimbIncrement)(limbs, limbCount);
      }
      return STATUS_CONST(SUCCESS);
    }),

    PROCEDURE(DecimalNormalize,
              (uint64_t *limbs, size_t limbCount, uint16_t *scale,
               bool *negative), {
      if (MODULE_IFUNC(Numeric, LimbIsZero)(limbs, limbCount)) {
        *scale = 0U;
        *negative = false;
        return;
      }
      const uint32_t base = (uint32_t)CNS(Numeric, Internal, DEFAULT_BASE);
      while (*scale > 0U &&
             MODULE_IFUNC(Numeric, LimbModU32)(limbs, limbCount, base) == 0U) {
        uint32_t rem = 0U;
        (void)MODULE_IFUNC(Numeric, LimbDivModU32)(limbs, limbCount, base,
                                                   &rem);
        (*scale)--;
      }
    }),

    OPERATION(DecimalAlignScales,
              (uint64_t *leftLimb, uint16_t *leftScale, uint64_t *rightLimb,
               uint16_t *rightScale, uint64_t *scratch, size_t limbCount), {
      if (*leftScale == *rightScale) {
        return STATUS_CONST(SUCCESS);
      }
      OPSTATUS status = STATUS_CONST(SUCCESS);
      if (*leftScale < *rightScale) {
        memcpy(scratch, leftLimb, limbCount * sizeof(uint64_t));
        status = MODULE_IFUNC(Numeric, LimbMulPow10)(
            leftLimb, limbCount, (uint32_t)(*rightScale - *leftScale));
        if (status == STATUS_CONST(SUCCESS)) {
          *leftScale = *rightScale;
          return STATUS_CONST(SUCCESS);
        }
        memcpy(leftLimb, scratch, limbCount * sizeof(uint64_t));
      } else {
        memcpy(scratch, rightLimb, limbCount * sizeof(uint64_t));
        status = MODULE_IFUNC(Numeric, LimbMulPow10)(
            rightLimb, limbCount, (uint32_t)(*leftScale - *rightScale));
        if (status == STATUS_CONST(SUCCESS)) {
          *rightScale = *leftScale;
          return STATUS_CONST(SUCCESS);
        }
        memcpy(rightLimb, scratch, limbCount * sizeof(uint64_t));
      }
      bool dummyLeftNeg = false;
      bool dummyRightNeg = false;
      MODULE_IFUNC(Numeric, DecimalNormalize)(leftLimb, limbCount, leftScale,
                                              &dummyLeftNeg);
      MODULE_IFUNC(Numeric, DecimalNormalize)(rightLimb, limbCount, rightScale,
                                              &dummyRightNeg);
      if (*leftScale == *rightScale) {
        return STATUS_CONST(SUCCESS);
      }
      if (*leftScale < *rightScale) {
        status = MODULE_IFUNC(Numeric, LimbMulPow10)(
            leftLimb, limbCount, (uint32_t)(*rightScale - *leftScale));
        if (status == STATUS_CONST(SUCCESS)) {
          *leftScale = *rightScale;
        }
        return status;
      }
      status = MODULE_IFUNC(Numeric, LimbMulPow10)(
          rightLimb, limbCount, (uint32_t)(*leftScale - *rightScale));
      if (status == STATUS_CONST(SUCCESS)) {
        *rightScale = *leftScale;
      }
      return status;
    }),

    FUNCTION(CMPOUT, DecimalCompare,
             (const uint64_t *leftLimb, uint16_t leftScale, bool leftNeg,
              const uint64_t *rightLimb, uint16_t rightScale, bool rightNeg,
              uint64_t *scratchLeft, uint64_t *scratchRight,
              size_t limbCount), {
      const bool leftZero =
          MODULE_IFUNC(Numeric, LimbIsZero)(leftLimb, limbCount);
      const bool rightZero =
          MODULE_IFUNC(Numeric, LimbIsZero)(rightLimb, limbCount);
      if (leftZero && rightZero) {
        return COMPARISON_CONST(EQUAL);
      }
      if (leftZero) {
        return rightNeg ? COMPARISON_CONST(HIGHER) : COMPARISON_CONST(LOWER);
      }
      if (rightZero) {
        return leftNeg ? COMPARISON_CONST(LOWER) : COMPARISON_CONST(HIGHER);
      }
      if (leftNeg != rightNeg) {
        return leftNeg ? COMPARISON_CONST(LOWER) : COMPARISON_CONST(HIGHER);
      }
      memcpy(scratchLeft, leftLimb, limbCount * sizeof(uint64_t));
      memcpy(scratchRight, rightLimb, limbCount * sizeof(uint64_t));
      CMPOUT magCmp = COMPARISON_CONST(EQUAL);
      if (leftScale < rightScale) {
        const OPSTATUS st = MODULE_IFUNC(Numeric, LimbMulPow10)(
            scratchLeft, limbCount, (uint32_t)(rightScale - leftScale));
        if (st != STATUS_CONST(SUCCESS)) {
          magCmp = COMPARISON_CONST(HIGHER);
        } else {
          magCmp = MODULE_IFUNC(Numeric, LimbCompare)(scratchLeft, scratchRight,
                                                      limbCount);
        }
      } else if (rightScale < leftScale) {
        const OPSTATUS st = MODULE_IFUNC(Numeric, LimbMulPow10)(
            scratchRight, limbCount, (uint32_t)(leftScale - rightScale));
        if (st != STATUS_CONST(SUCCESS)) {
          magCmp = COMPARISON_CONST(LOWER);
        } else {
          magCmp = MODULE_IFUNC(Numeric, LimbCompare)(scratchLeft, scratchRight,
                                                      limbCount);
        }
      } else {
        magCmp = MODULE_IFUNC(Numeric, LimbCompare)(scratchLeft, scratchRight,
                                                    limbCount);
      }
      if (leftNeg) {
        if (magCmp == COMPARISON_CONST(LOWER)) {
          return COMPARISON_CONST(HIGHER);
        }
        if (magCmp == COMPARISON_CONST(HIGHER)) {
          return COMPARISON_CONST(LOWER);
        }
      }
      return magCmp;
    }),

    OPERATION(DecimalFromCString,
              (uint64_t *limbs, size_t limbCount, uint16_t *outScale,
               bool *outNegative, const char *text), {
      if (!text || text[0] == '\0') {
        return STATUS_CONST(INVALID_ARGUMENT);
      }
      MODULE_IFUNC(Numeric, LimbClear)(limbs, limbCount);
      bool negative = false;
      size_t idx = 0U;
      if (text[idx] == '-') {
        negative = true;
        ++idx;
      } else if (text[idx] == '+') {
        ++idx;
      }
      bool seenDot = false;
      bool seenDigit = false;
      uint32_t scale = 0U;
      const uint32_t base = (uint32_t)CNS(Numeric, Internal, DEFAULT_BASE);
      for (; text[idx] != '\0'; ++idx) {
        const char ch = text[idx];
        if (ch == '.') {
          if (seenDot) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          seenDot = true;
          continue;
        }
        if (ch < '0' || ch > '9') {
          return STATUS_CONST(INVALID_ARGUMENT);
        }
        seenDigit = true;
        if (seenDot) {
          if (scale >= (uint32_t)UINT16_MAX) {
            return STATUS_CONST(ARITHMETIC_OVERFLOW);
          }
          ++scale;
        }
        const uint32_t digit = (uint32_t)(ch - '0');
        OPSTATUS status =
            MODULE_IFUNC(Numeric, LimbMulU32)(limbs, limbCount, base);
        if (status != STATUS_CONST(SUCCESS)) {
          return status;
        }
        status = MODULE_IFUNC(Numeric, LimbAddU32)(limbs, limbCount, digit);
        if (status != STATUS_CONST(SUCCESS)) {
          return status;
        }
      }
      if (!seenDigit) {
        return STATUS_CONST(INVALID_ARGUMENT);
      }
      *outScale = (uint16_t)scale;
      *outNegative =
          MODULE_IFUNC(Numeric, LimbIsZero)(limbs, limbCount) ? false : negative;
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(DecimalToCString,
              (uint64_t *scratch, size_t limbCount, uint16_t scale,
               bool negative, char *buffer, size_t bufferSize), {
      if (!buffer || bufferSize == 0U) {
        return STATUS_CONST(INVALID_ARGUMENT);
      }
      if (MODULE_IFUNC(Numeric, LimbIsZero)(scratch, limbCount)) {
        const size_t needed = scale == 0U ? 2U : (size_t)scale + 3U;
        if (bufferSize < needed) {
          return STATUS_CONST(OUT_OF_RANGE);
        }
        buffer[0] = '0';
        if (scale > 0U) {
          buffer[1] = '.';
          memset(&buffer[2], '0', (size_t)scale);
          buffer[(size_t)scale + 2U] = '\0';
        } else {
          buffer[1] = '\0';
        }
        return STATUS_CONST(SUCCESS);
      }
      const uint32_t base = (uint32_t)CNS(Numeric, Internal, DEFAULT_BASE);
      size_t rawLen = 0U;
      while (!MODULE_IFUNC(Numeric, LimbIsZero)(scratch, limbCount)) {
        if (rawLen + 1U >= bufferSize) {
          return STATUS_CONST(OUT_OF_RANGE);
        }
        uint32_t digit = 0U;
        (void)MODULE_IFUNC(Numeric, LimbDivModU32)(scratch, limbCount, base,
                                                   &digit);
        buffer[rawLen++] = (char)('0' + digit);
      }
      for (size_t i = 0U; i < rawLen / 2U; ++i) {
        const char tmp = buffer[i];
        buffer[i] = buffer[rawLen - i - 1U];
        buffer[rawLen - i - 1U] = tmp;
      }
      const size_t signLen = negative ? 1U : 0U;
      size_t outLen = 0U;
      if (scale == 0U) {
        outLen = signLen + rawLen;
      } else if (rawLen <= (size_t)scale) {
        outLen = signLen + 2U + (size_t)scale;
      } else {
        outLen = signLen + rawLen + 1U;
      }
      if (bufferSize <= outLen) {
        return STATUS_CONST(OUT_OF_RANGE);
      }
      if (scale == 0U) {
        if (negative) {
          memmove(&buffer[1], buffer, rawLen);
          buffer[0] = '-';
        }
        buffer[outLen] = '\0';
        return STATUS_CONST(SUCCESS);
      }
      if (rawLen <= (size_t)scale) {
        const size_t leadZeros = (size_t)scale - rawLen;
        const size_t prefixLen = signLen + 2U + leadZeros;
        memmove(&buffer[prefixLen], buffer, rawLen);
        size_t pos = 0U;
        if (negative) {
          buffer[pos++] = '-';
        }
        buffer[pos++] = '0';
        buffer[pos++] = '.';
        if (leadZeros > 0U) {
          memset(&buffer[pos], '0', leadZeros);
        }
        buffer[outLen] = '\0';
        return STATUS_CONST(SUCCESS);
      }
      const size_t intDigits = rawLen - (size_t)scale;
      if (negative) {
        memmove(&buffer[1U + intDigits + 1U], &buffer[intDigits],
                (size_t)scale);
        memmove(&buffer[1], buffer, intDigits);
        buffer[0] = '-';
        buffer[1U + intDigits] = '.';
      } else {
        memmove(&buffer[intDigits + 1U], &buffer[intDigits], (size_t)scale);
        buffer[intDigits] = '.';
      }
      buffer[outLen] = '\0';
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(LimbFromCStringBase,
              (uint64_t *limbs, size_t limbCount, const char *text,
               unsigned base), {
      if (!text || text[0] == '\0' ||
          base < (unsigned)CNS(Numeric, Internal, MIN_BASE) ||
          base > (unsigned)CNS(Numeric, Internal, MAX_BASE)) {
        return STATUS_CONST(INVALID_ARGUMENT);
      }
      MODULE_IFUNC(Numeric, LimbClear)(limbs, limbCount);
      for (size_t i = 0U; text[i] != '\0'; ++i) {
        const char ch = text[i];
        unsigned digit = base;
        if (ch >= '0' && ch <= '9') {
          digit = (unsigned)(ch - '0');
        } else if (ch >= 'a' && ch <= 'z') {
          digit = (unsigned)(ch - 'a') + 10U;
        } else if (ch >= 'A' && ch <= 'Z') {
          digit = (unsigned)(ch - 'A') + 10U;
        }
        if (digit >= base) {
          return STATUS_CONST(INVALID_ARGUMENT);
        }
        OPSTATUS status =
            MODULE_IFUNC(Numeric, LimbMulU32)(limbs, limbCount, (uint32_t)base);
        if (status != STATUS_CONST(SUCCESS)) {
          return status;
        }
        status = MODULE_IFUNC(Numeric, LimbAddU32)(limbs, limbCount,
                                                   (uint32_t)digit);
        if (status != STATUS_CONST(SUCCESS)) {
          return status;
        }
      }
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(SignedNegChecked,
              (int64_t value, int64_t minVal, int64_t *out), {
      if (value == minVal) {
        return STATUS_CONST(ARITHMETIC_OVERFLOW);
      }
      *out = -value;
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(SignedAddChecked,
              (int64_t a, int64_t b, int64_t minVal, int64_t maxVal,
               int64_t *out), {
      if (b > 0) {
        if (a > maxVal - b) {
          return STATUS_CONST(ARITHMETIC_OVERFLOW);
        }
      } else if (b < 0) {
        if (a < minVal - b) {
          return STATUS_CONST(ARITHMETIC_OVERFLOW);
        }
      }
      *out = a + b;
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(SignedMulChecked,
              (int64_t a, int64_t b, int64_t minVal, int64_t maxVal,
               int64_t *out), {
      if (a == 0 || b == 0) {
        *out = 0;
        return STATUS_CONST(SUCCESS);
      }
      const bool neg = (a < 0) != (b < 0);
      const uint64_t ua = a < 0 ? (uint64_t)0U - (uint64_t)a : (uint64_t)a;
      const uint64_t ub = b < 0 ? (uint64_t)0U - (uint64_t)b : (uint64_t)b;
      uint64_t lo = 0U;
      uint64_t hi = 0U;
      MODULE_IFUNC(Numeric, MulU64Wide)(ua, ub, &lo, &hi);
      if (hi != 0U) {
        return STATUS_CONST(ARITHMETIC_OVERFLOW);
      }
      if (neg) {
        const uint64_t maxNegMag = (uint64_t)0U - (uint64_t)minVal;
        if (lo > maxNegMag) {
          return STATUS_CONST(ARITHMETIC_OVERFLOW);
        }
        *out = (lo == maxNegMag) ? minVal : -(int64_t)lo;
      } else {
        if (lo > (uint64_t)maxVal) {
          return STATUS_CONST(ARITHMETIC_OVERFLOW);
        }
        *out = (int64_t)lo;
      }
      return STATUS_CONST(SUCCESS);
    }),

    FUNCTION(CMPOUT, RationalCompare64,
             (int64_t aNum, int64_t aDen, int64_t bNum, int64_t bDen), {
      const bool aNeg = (aNum != 0) && ((aNum < 0) != (aDen < 0));
      const bool bNeg = (bNum != 0) && ((bNum < 0) != (bDen < 0));
      if (aNum == 0 && bNum == 0) {
        return COMPARISON_CONST(EQUAL);
      }
      if (aNeg != bNeg) {
        return aNeg ? COMPARISON_CONST(LOWER) : COMPARISON_CONST(HIGHER);
      }
      if (aNum == 0) {
        return bNeg ? COMPARISON_CONST(HIGHER) : COMPARISON_CONST(LOWER);
      }
      if (bNum == 0) {
        return aNeg ? COMPARISON_CONST(LOWER) : COMPARISON_CONST(HIGHER);
      }
      const uint64_t uANum =
          aNum < 0 ? (uint64_t)0U - (uint64_t)aNum : (uint64_t)aNum;
      const uint64_t uADen =
          aDen < 0 ? (uint64_t)0U - (uint64_t)aDen : (uint64_t)aDen;
      const uint64_t uBNum =
          bNum < 0 ? (uint64_t)0U - (uint64_t)bNum : (uint64_t)bNum;
      const uint64_t uBDen =
          bDen < 0 ? (uint64_t)0U - (uint64_t)bDen : (uint64_t)bDen;
      uint64_t lhsLo = 0U, lhsHi = 0U;
      uint64_t rhsLo = 0U, rhsHi = 0U;
      MODULE_IFUNC(Numeric, MulU64Wide)(uANum, uBDen, &lhsLo, &lhsHi);
      MODULE_IFUNC(Numeric, MulU64Wide)(uBNum, uADen, &rhsLo, &rhsHi);
      CMPOUT magCmp = COMPARISON_CONST(EQUAL);
      if (lhsHi < rhsHi || (lhsHi == rhsHi && lhsLo < rhsLo)) {
        magCmp = COMPARISON_CONST(LOWER);
      } else if (lhsHi > rhsHi || (lhsHi == rhsHi && lhsLo > rhsLo)) {
        magCmp = COMPARISON_CONST(HIGHER);
      }
      if (aNeg) {
        if (magCmp == COMPARISON_CONST(LOWER)) {
          return COMPARISON_CONST(HIGHER);
        }
        if (magCmp == COMPARISON_CONST(HIGHER)) {
          return COMPARISON_CONST(LOWER);
        }
      }
      return magCmp;
    })
  )
));

#ifndef TEMPLATE_Numeric
#define TEMPLATE_Numeric(TARGET, ...) NS(TEMPLATE_Numeric, TARGET)(__VA_ARGS__)
#endif

/* EOF */
