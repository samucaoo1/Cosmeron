#pragma once

#ifndef COSMERON_INTERNAL_NO_AUTO_INSTANTIATE
#define COSMERON_INTERNAL_NO_AUTO_INSTANTIATE
#define COSMERON_BIT_LIMBS_RESTORE_AUTO_INSTANTIATE
#endif
#include "../Bit.h"
#ifdef COSMERON_BIT_LIMBS_RESTORE_AUTO_INSTANTIATE
#undef COSMERON_INTERNAL_NO_AUTO_INSTANTIATE
#undef COSMERON_BIT_LIMBS_RESTORE_AUTO_INSTANTIATE
#endif

#include <string.h>

/* ========================================================================== */
/* Shared Internal Limb Helpers (Zero FunctionTable Overhead)                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Bit,
  INTERNAL(
    FUNCTION(uint64_t, LimbsTailMask, (size_t bitCount), {
      if (bitCount == 0U)
        return 0U;
      const size_t limbBits = (size_t)CNS(Bit, Internal, U64_BITS);
      const size_t rem = bitCount % limbBits;
      if (rem == 0U)
        return UINT64_MAX;
      uint64_t mask = 0U;
      MODULE_FUNC(Bit, 64, MaskRange)((uint8_t)(rem - 1U), 0U, &mask);
      return mask;
    }),

    PROCEDURE(LimbsMaskTail,
              (uint64_t *limbs, size_t limbCount, size_t bitCount), {
      if (!limbs || limbCount == 0U || bitCount == 0U)
        return;
      limbs[limbCount - 1U] &= MODULE_IFUNC(Bit, LimbsTailMask)(bitCount);
    }),

    FUNCTION(size_t, LimbsPopcount,
             (const uint64_t *limbs, size_t limbCount, size_t bitCount), {
      if (!limbs || limbCount == 0U || bitCount == 0U)
        return 0U;
      size_t total = 0U;
      for (size_t i = 0U; i + 1U < limbCount; ++i)
        total += MODULE_FUNC(Bit, 64, Popcount)(limbs[i]);
      total += MODULE_FUNC(Bit, 64, Popcount)(
          limbs[limbCount - 1U] & MODULE_IFUNC(Bit, LimbsTailMask)(bitCount));
      return total;
    }),

    PREDICATE(LimbsAny,
              (const uint64_t *limbs, size_t limbCount, size_t bitCount), {
      if (!limbs || limbCount == 0U || bitCount == 0U)
        return false;
      for (size_t i = 0U; i + 1U < limbCount; ++i) {
        if (limbs[i] != 0U)
          return true;
      }
      return (limbs[limbCount - 1U] &
              MODULE_IFUNC(Bit, LimbsTailMask)(bitCount)) != 0U;
    }),

    PREDICATE(LimbsAll,
              (const uint64_t *limbs, size_t limbCount, size_t bitCount), {
      if (!limbs || limbCount == 0U || bitCount == 0U)
        return false;
      for (size_t i = 0U; i + 1U < limbCount; ++i) {
        if (limbs[i] != UINT64_MAX)
          return false;
      }
      const uint64_t mask = MODULE_IFUNC(Bit, LimbsTailMask)(bitCount);
      return (limbs[limbCount - 1U] & mask) == mask;
    }),

    PREDICATE(LimbsEqual,
              (const uint64_t *left, const uint64_t *right, size_t limbCount,
               size_t bitCount), {
      if (!left || !right)
        return left == right;
      if (limbCount == 0U || bitCount == 0U)
        return true;
      for (size_t i = 0U; i + 1U < limbCount; ++i) {
        if (left[i] != right[i])
          return false;
      }
      const uint64_t mask = MODULE_IFUNC(Bit, LimbsTailMask)(bitCount);
      return (left[limbCount - 1U] & mask) == (right[limbCount - 1U] & mask);
    }),

    PREDICATE(LimbsIsSubset,
              (const uint64_t *subset, const uint64_t *superset,
               size_t limbCount, size_t bitCount), {
      if (!subset || !superset)
        return false;
      if (limbCount == 0U || bitCount == 0U)
        return true;
      for (size_t i = 0U; i + 1U < limbCount; ++i) {
        if ((subset[i] & ~superset[i]) != 0U)
          return false;
      }
      const uint64_t mask = MODULE_IFUNC(Bit, LimbsTailMask)(bitCount);
      return ((subset[limbCount - 1U] & mask) &
              ~(superset[limbCount - 1U] & mask)) == 0U;
    }),

    PREDICATE(LimbsIntersects,
              (const uint64_t *left, const uint64_t *right, size_t limbCount,
               size_t bitCount), {
      if (!left || !right || limbCount == 0U || bitCount == 0U)
        return false;
      for (size_t i = 0U; i + 1U < limbCount; ++i) {
        if ((left[i] & right[i]) != 0U)
          return true;
      }
      const uint64_t mask = MODULE_IFUNC(Bit, LimbsTailMask)(bitCount);
      return ((left[limbCount - 1U] & mask) &
              (right[limbCount - 1U] & mask)) != 0U;
    }),

    PROCEDURE(LimbsSetRange,
              (uint64_t *limbs, size_t startBit, size_t endBit), {
      if (!limbs || startBit >= endBit)
        return;
      const size_t limbBits = (size_t)CNS(Bit, Internal, U64_BITS);
      const size_t firstLimb = startBit / limbBits;
      const size_t lastLimb = (endBit - 1U) / limbBits;
      const uint64_t startMask = UINT64_MAX << (startBit % limbBits);
      const uint64_t endMask = MODULE_IFUNC(Bit, LimbsTailMask)(endBit);
      if (firstLimb == lastLimb) {
        MODULE_FUNC(Bit, 64, MaskSet)(&limbs[firstLimb], startMask & endMask);
        return;
      }
      MODULE_FUNC(Bit, 64, MaskSet)(&limbs[firstLimb], startMask);
      for (size_t i = firstLimb + 1U; i < lastLimb; ++i)
        limbs[i] = UINT64_MAX;
      MODULE_FUNC(Bit, 64, MaskSet)(&limbs[lastLimb], endMask);
    }),

    PROCEDURE(LimbsClearRange,
              (uint64_t *limbs, size_t startBit, size_t endBit), {
      if (!limbs || startBit >= endBit)
        return;
      const size_t limbBits = (size_t)CNS(Bit, Internal, U64_BITS);
      const size_t firstLimb = startBit / limbBits;
      const size_t lastLimb = (endBit - 1U) / limbBits;
      const uint64_t startMask = UINT64_MAX << (startBit % limbBits);
      const uint64_t endMask = MODULE_IFUNC(Bit, LimbsTailMask)(endBit);
      if (firstLimb == lastLimb) {
        MODULE_FUNC(Bit, 64, MaskClear)(&limbs[firstLimb], startMask & endMask);
        return;
      }
      MODULE_FUNC(Bit, 64, MaskClear)(&limbs[firstLimb], startMask);
      for (size_t i = firstLimb + 1U; i < lastLimb; ++i)
        limbs[i] = 0U;
      MODULE_FUNC(Bit, 64, MaskClear)(&limbs[lastLimb], endMask);
    }),

    PROCEDURE(LimbsFlipRange,
              (uint64_t *limbs, size_t startBit, size_t endBit), {
      if (!limbs || startBit >= endBit)
        return;
      const size_t limbBits = (size_t)CNS(Bit, Internal, U64_BITS);
      const size_t firstLimb = startBit / limbBits;
      const size_t lastLimb = (endBit - 1U) / limbBits;
      const uint64_t startMask = UINT64_MAX << (startBit % limbBits);
      const uint64_t endMask = MODULE_IFUNC(Bit, LimbsTailMask)(endBit);
      if (firstLimb == lastLimb) {
        MODULE_FUNC(Bit, 64, MaskFlip)(&limbs[firstLimb], startMask & endMask);
        return;
      }
      MODULE_FUNC(Bit, 64, MaskFlip)(&limbs[firstLimb], startMask);
      for (size_t i = firstLimb + 1U; i < lastLimb; ++i)
        limbs[i] ^= UINT64_MAX;
      MODULE_FUNC(Bit, 64, MaskFlip)(&limbs[lastLimb], endMask);
    }),

    PREDICATE(LimbsFindFirstSet,
              (const uint64_t *limbs, size_t limbCount, size_t bitCount,
               size_t *outBit), {
      if (!limbs || !outBit || limbCount == 0U || bitCount == 0U)
        return false;
      const size_t limbBits = (size_t)CNS(Bit, Internal, U64_BITS);
      for (size_t i = 0U; i < limbCount; ++i) {
        uint64_t word = limbs[i];
        if (i + 1U == limbCount)
          word &= MODULE_IFUNC(Bit, LimbsTailMask)(bitCount);
        if (word != 0U) {
          *outBit = (i * limbBits) +
                    MODULE_FUNC(Bit, 64, CountTrailingZeros)(word);
          return true;
        }
      }
      return false;
    }),

    PREDICATE(LimbsFindLastSet,
              (const uint64_t *limbs, size_t limbCount, size_t bitCount,
               size_t *outBit), {
      if (!limbs || !outBit || limbCount == 0U || bitCount == 0U)
        return false;
      const size_t limbBits = (size_t)CNS(Bit, Internal, U64_BITS);
      for (size_t i = limbCount; i-- > 0U;) {
        uint64_t word = limbs[i];
        if (i + 1U == limbCount)
          word &= MODULE_IFUNC(Bit, LimbsTailMask)(bitCount);
        if (word != 0U) {
          *outBit = (i * limbBits) +
                    (limbBits - 1U -
                     MODULE_FUNC(Bit, 64, CountLeadingZeros)(word));
          return true;
        }
      }
      return false;
    }),

    PREDICATE(LimbsFindFirstZero,
              (const uint64_t *limbs, size_t limbCount, size_t bitCount,
               size_t *outBit), {
      if (!limbs || !outBit || limbCount == 0U || bitCount == 0U)
        return false;
      const size_t limbBits = (size_t)CNS(Bit, Internal, U64_BITS);
      for (size_t i = 0U; i < limbCount; ++i) {
        uint64_t inverted = ~limbs[i];
        if (i + 1U == limbCount)
          inverted &= MODULE_IFUNC(Bit, LimbsTailMask)(bitCount);
        if (inverted != 0U) {
          *outBit = (i * limbBits) +
                    MODULE_FUNC(Bit, 64, CountTrailingZeros)(inverted);
          return true;
        }
      }
      return false;
    }),

    PREDICATE(LimbsFindNextSet,
              (const uint64_t *limbs, size_t limbCount, size_t bitCount,
               size_t startBit, size_t *outBit), {
      if (!limbs || !outBit || limbCount == 0U || startBit >= bitCount)
        return false;
      const size_t limbBits = (size_t)CNS(Bit, Internal, U64_BITS);
      const size_t startLimb = startBit / limbBits;
      const size_t startRem = startBit % limbBits;
      for (size_t i = startLimb; i < limbCount; ++i) {
        uint64_t word = limbs[i];
        if (i == startLimb)
          word &= (UINT64_MAX << startRem);
        if (i + 1U == limbCount)
          word &= MODULE_IFUNC(Bit, LimbsTailMask)(bitCount);
        if (word != 0U) {
          *outBit = (i * limbBits) +
                    MODULE_FUNC(Bit, 64, CountTrailingZeros)(word);
          return true;
        }
      }
      return false;
    }),

    PREDICATE(LimbsFindNextZero,
              (const uint64_t *limbs, size_t limbCount, size_t bitCount,
               size_t startBit, size_t *outBit), {
      if (!limbs || !outBit || limbCount == 0U || startBit >= bitCount)
        return false;
      const size_t limbBits = (size_t)CNS(Bit, Internal, U64_BITS);
      const size_t startLimb = startBit / limbBits;
      const size_t startRem = startBit % limbBits;
      for (size_t i = startLimb; i < limbCount; ++i) {
        uint64_t inverted = ~limbs[i];
        if (i == startLimb)
          inverted &= (UINT64_MAX << startRem);
        if (i + 1U == limbCount)
          inverted &= MODULE_IFUNC(Bit, LimbsTailMask)(bitCount);
        if (inverted != 0U) {
          *outBit = (i * limbBits) +
                    MODULE_FUNC(Bit, 64, CountTrailingZeros)(inverted);
          return true;
        }
      }
      return false;
    }),

    PROCEDURE(LimbsShiftLeft,
              (uint64_t *limbs, size_t limbCount, size_t bitCount,
               size_t shift), {
      if (!limbs || limbCount == 0U || bitCount == 0U || shift == 0U)
        return;
      if (shift >= bitCount) {
        memset(limbs, 0, limbCount * sizeof(uint64_t));
        return;
      }
      const size_t limbBits = (size_t)CNS(Bit, Internal, U64_BITS);
      const size_t wholeLimbShift = shift / limbBits;
      const size_t intraLimbShift = shift % limbBits;
      if (wholeLimbShift > 0U) {
        for (size_t i = limbCount; i-- > wholeLimbShift;)
          limbs[i] = limbs[i - wholeLimbShift];
        memset(limbs, 0, wholeLimbShift * sizeof(uint64_t));
      }
      if (intraLimbShift > 0U) {
        for (size_t i = limbCount; i-- > wholeLimbShift + 1U;)
          limbs[i] = (limbs[i] << intraLimbShift) |
                     (limbs[i - 1U] >> (limbBits - intraLimbShift));
        limbs[wholeLimbShift] <<= intraLimbShift;
      }
      MODULE_IFUNC(Bit, LimbsMaskTail)(limbs, limbCount, bitCount);
    }),

    PROCEDURE(LimbsShiftRight,
              (uint64_t *limbs, size_t limbCount, size_t bitCount,
               size_t shift), {
      if (!limbs || limbCount == 0U || bitCount == 0U || shift == 0U)
        return;
      if (shift >= bitCount) {
        memset(limbs, 0, limbCount * sizeof(uint64_t));
        return;
      }
      MODULE_IFUNC(Bit, LimbsMaskTail)(limbs, limbCount, bitCount);
      const size_t limbBits = (size_t)CNS(Bit, Internal, U64_BITS);
      const size_t wholeLimbShift = shift / limbBits;
      const size_t intraLimbShift = shift % limbBits;
      const size_t activeLimbs = limbCount - wholeLimbShift;
      if (wholeLimbShift > 0U) {
        for (size_t i = 0U; i < activeLimbs; ++i)
          limbs[i] = limbs[i + wholeLimbShift];
        memset(&limbs[activeLimbs], 0, wholeLimbShift * sizeof(uint64_t));
      }
      if (intraLimbShift > 0U) {
        for (size_t i = 0U; i + 1U < activeLimbs; ++i)
          limbs[i] = (limbs[i] >> intraLimbShift) |
                     (limbs[i + 1U] << (limbBits - intraLimbShift));
        limbs[activeLimbs - 1U] >>= intraLimbShift;
      }
    })
  )
));

/* EOF */
