#pragma once

#include "../../Condition/Status.h"
#include "../../Module/Module.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(MEMORY_DISABLE_FUNCTION_TABLE) &&                                  \
    !defined(COSMERON_DISABLE_FT_Memory)
#define COSMERON_DISABLE_FT_Memory 1
#endif

/* ========================================================================== */
/* Internal Shared Infrastructure for Memory Module                           */
/* ========================================================================== */

typedef union MODULE_ITYPE(Memory, MaxAlignment_InternalType_) {
  long double longDoubleValue;
  double doubleValue;
  long long integerValue;
  void *pointerValue;
} MODULE_ITYPE(Memory, MaxAlignment_InternalType_);

#define COSMERON_MACRO_INTERNAL_MEMORY_MAX_ALIGNMENT                           \
  _Alignof(MODULE_ITYPE(Memory, MaxAlignment_InternalType_))

COSMERON_PROTECTED(MODULE(Memory,
  INTERNAL(
    FUNCTION(size_t, MaxAlignment, (void), {
      return _Alignof(MODULE_ITYPE(Memory, MaxAlignment_InternalType_));
    }),

    OPERATION(CheckedMultiplySize, (size_t count, size_t elementSize, size_t *outSize), {
      if (!outSize)
        return STATUS_CONST(INVALID_ARGUMENT);

      if (elementSize != 0U && count > SIZE_MAX / elementSize)
        return STATUS_CONST(ARITHMETIC_OVERFLOW);

      *outSize = count * elementSize;
      return STATUS_CONST(SUCCESS);
    }),

    PROCEDURE(WritePointer, (void *outPointerObject, void *value), {
      memcpy(outPointerObject, &value, sizeof(void *));
    }),

    FUNCTION(void *, ReadPointer, (const void *pointerObject), {
      void *value = NULL;
      memcpy(&value, pointerObject, sizeof(void *));
      return value;
    }),

    FUNCTION(size_t, AlignUp, (size_t value, size_t alignment), {
      return (value + (alignment - 1U)) & ~(alignment - 1U);
    }),

    OPERATION(SizeToClassIndex, (size_t size, size_t *outIndex), {
      if (!outIndex || size == 0U) {
        return STATUS_CONST(INVALID_ARGUMENT);
      }

      if (size <= 128U) {
        *outIndex = (size - 1U) >> 4U;
        return STATUS_CONST(SUCCESS);
      }
      if (size <= 256U) {
        *outIndex = 8U + ((size - 129U) >> 5U);
        return STATUS_CONST(SUCCESS);
      }
      if (size <= 512U) {
        *outIndex = 12U + ((size - 257U) >> 6U);
        return STATUS_CONST(SUCCESS);
      }
      if (size <= 1024U) {
        *outIndex = 16U + ((size - 513U) >> 7U);
        return STATUS_CONST(SUCCESS);
      }
      if (size <= 2048U) {
        *outIndex = 20U + ((size - 1025U) >> 8U);
        return STATUS_CONST(SUCCESS);
      }
      return STATUS_CONST(OUT_OF_RANGE);
    }),

    FUNCTION(void *, FinalizeLargeAlloc,
             (void *spanPtr, size_t dataOffset, size_t size, size_t numPages,
              uintptr_t *ioMinAddr, uintptr_t *ioMaxAddr, size_t *ioPageCount,
              size_t *ioLargeObjCount, size_t *ioTotalAlloc,
              size_t *ioLiveBytes), {
      uintptr_t startAddr = (uintptr_t)spanPtr + dataOffset;
      uintptr_t endAddr = startAddr + size;
      if (startAddr < *ioMinAddr) {
        *ioMinAddr = startAddr;
      }
      if (endAddr > *ioMaxAddr) {
        *ioMaxAddr = endAddr;
      }
      *ioPageCount += numPages;
      (*ioLargeObjCount)++;
      *ioTotalAlloc += size;
      *ioLiveBytes += size;
      void *dataPtr = (void *)startAddr;
      memset(dataPtr, 0, size);
      return dataPtr;
    })
  )
));

#define COSMERON_MACRO_INTERNAL_MEMORY_SIZE_CLASS_TABLE(X)                     \
  X((16U))                                                                     \
  X((32U))                                                                     \
  X((48U))                                                                     \
  X((64U))                                                                     \
  X((80U))                                                                     \
  X((96U))                                                                     \
  X((112U))                                                                    \
  X((128U))                                                                    \
  X((160U))                                                                    \
  X((192U))                                                                    \
  X((224U))                                                                    \
  X((256U))                                                                    \
  X((320U))                                                                    \
  X((384U))                                                                    \
  X((448U))                                                                    \
  X((512U))                                                                    \
  X((640U))                                                                    \
  X((768U))                                                                    \
  X((896U))                                                                    \
  X((1024U))                                                                   \
  X((1280U))                                                                   \
  X((1536U))                                                                   \
  X((1792U))                                                                   \
  X((2048U))

ITABLE_ARRAY_DEF(MODULE_NS(Memory), size_t, SizeClassTable,
                 COSMERON_MACRO_INTERNAL_MEMORY_SIZE_CLASS_TABLE, 1)

/* ==========================================================================
 * Module Template Forwarding Helper
 * Enables: TEMPLATE_INSTANTIATE(Memory, Target, Params...)
 * ========================================================================== */

#ifndef TEMPLATE_Memory
#define TEMPLATE_Memory(TARGET, ...) NS(TEMPLATE_Memory, TARGET)(__VA_ARGS__)
#endif

#define COSMERON_MACRO_INTERNAL_MEMORY_CHUNK_INIT_AND_SPLIT(                   \
    SUBMOD, CHUNK_TYPE, PAGE_TYPE, FREE_STATE, SELF, CHUNK_RAW, ALIGNED_MEM,   \
    RAW_MEM, RAW_SIZE, PAGES_PER_CHUNK, PAGE_SIZE, OUT_FIRST_PAGE)             \
  do {                                                                         \
    CHUNK_TYPE *cmChunk = (CHUNK_TYPE *)(CHUNK_RAW);                           \
    uintptr_t cmBaseAddr = (uintptr_t)(ALIGNED_MEM);                           \
    PAGE_TYPE *cmFirstPage = (PAGE_TYPE *)cmBaseAddr;                          \
    cmChunk->rawBlock = (RAW_MEM);                                             \
    cmChunk->rawSize = (RAW_SIZE);                                             \
    cmChunk->totalPages = (PAGES_PER_CHUNK);                                   \
    cmChunk->activePages = 1U;                                                 \
    cmChunk->prev = NULL;                                                      \
    cmChunk->next = (SELF)->chunks;                                            \
    if ((SELF)->chunks) {                                                      \
      (SELF)->chunks->prev = cmChunk;                                          \
    }                                                                          \
    (SELF)->chunks = cmChunk;                                                  \
    for (size_t cmIdx = (PAGES_PER_CHUNK) - 1U; cmIdx >= 1U; --cmIdx) {        \
      PAGE_TYPE *cmFreePage =                                                  \
          (PAGE_TYPE *)(cmBaseAddr + (cmIdx * (PAGE_SIZE)));                   \
      memset(cmFreePage, 0, sizeof(PAGE_TYPE));                                \
      cmFreePage->ownerChunk = cmChunk;                                        \
      cmFreePage->state = (FREE_STATE);                                        \
      MODULE_IFUNC(Memory, SUBMOD, PrependPage)(&(SELF)->freePages,            \
                                                cmFreePage);                   \
      (SELF)->freePageCount++;                                                 \
    }                                                                          \
    memset(cmFirstPage, 0, sizeof(PAGE_TYPE));                                 \
    cmFirstPage->ownerChunk = cmChunk;                                         \
    (OUT_FIRST_PAGE) = cmFirstPage;                                            \
  } while (0)

#define COSMERON_MACRO_INTERNAL_MEMORY_CHUNK_RECLAIM(SUBMOD, CHUNK_TYPE,       \
                                                     PAGE_TYPE, SELF, CHUNK)   \
  do {                                                                         \
    PAGE_TYPE *cmPage = (SELF)->freePages;                                     \
    void *cmRaw = NULL;                                                        \
    size_t cmRawSize = 0U;                                                     \
    while (cmPage) {                                                           \
      PAGE_TYPE *cmNext = cmPage->next;                                        \
      if (cmPage->ownerChunk == (CHUNK)) {                                     \
        MODULE_IFUNC(Memory, SUBMOD, UnlinkPage)(&(SELF)->freePages, cmPage);  \
        if ((SELF)->freePageCount > 0U) {                                      \
          (SELF)->freePageCount--;                                             \
        }                                                                      \
      }                                                                        \
      cmPage = cmNext;                                                         \
    }                                                                          \
    if ((CHUNK)->prev) {                                                       \
      (CHUNK)->prev->next = (CHUNK)->next;                                     \
    } else {                                                                   \
      (SELF)->chunks = (CHUNK)->next;                                          \
    }                                                                          \
    if ((CHUNK)->next) {                                                       \
      (CHUNK)->next->prev = (CHUNK)->prev;                                     \
    }                                                                          \
    cmRaw = (CHUNK)->rawBlock;                                                 \
    cmRawSize = (CHUNK)->rawSize;                                              \
    MODULE_IFUNC(Memory, SUBMOD, BackFree)(SELF, cmRaw, cmRawSize);            \
    MODULE_IFUNC(Memory, SUBMOD, BackFree)(SELF, CHUNK, sizeof(CHUNK_TYPE));   \
  } while (0)

#define COSMERON_MACRO_INTERNAL_MEMORY_BITMAP_ACQUIRE_CELL(                    \
    PAGE, BITMAP_WORDS, WORD_BITS, OUT_INDEX, OUT_FOUND)                       \
  do {                                                                         \
    for (size_t cmWord = 0U; cmWord < (BITMAP_WORDS); ++cmWord) {              \
      uint64_t cmFreeBits = ~(PAGE)->allocBitmap[cmWord];                      \
      if (cmFreeBits != 0ULL) {                                                \
        size_t cmBit = MODULE_IFUNC(Bit, CountTrailingZeros64)(cmFreeBits,     \
                                                               (WORD_BITS));   \
        uint16_t cmCellIdx = (uint16_t)((cmWord * (WORD_BITS)) + cmBit);       \
        if (cmCellIdx < (PAGE)->cellCount) {                                   \
          (PAGE)->allocBitmap[cmWord] |= (1ULL << cmBit);                      \
          (OUT_INDEX) = cmCellIdx;                                             \
          (OUT_FOUND) = true;                                                  \
          break;                                                               \
        }                                                                      \
      }                                                                        \
    }                                                                          \
  } while (0)

/* EOF */
