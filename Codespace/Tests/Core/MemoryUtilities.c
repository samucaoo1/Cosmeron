#include "../../Cosmeron/Core/Memory/Alloc.h"
#include "../../Cosmeron/Core/Memory/Arena.h"
#include "../../Cosmeron/Core/Algorithm/Swap.h"

#include <stdint.h>

TEMPLATE_INSTANTIATE(Algorithm, Swap, int, int);

typedef struct MemoryUtilities_Aligned {
  long double value;
  void *pointer;
} MemoryUtilities_Aligned;

int main(void) {
  MODULE_TYPE(Memory, Arena) arena = {0};
  int *values = NULL;
  int left = 1;
  int right = 2;
  unsigned char *byte = NULL;
  MemoryUtilities_Aligned *aligned = NULL;
  size_t savedOffset;
  void *raw = NULL;
  void *rawArray = NULL;
  void *rawAligned = NULL;
  void *rawArrayAligned = NULL;
  int *typedDirect = NULL;
  unsigned char overlap[4] = {1U, 2U, 3U, 4U};

  if (MODULE_FUNC(Memory, Arena, Init)(&arena) != STATUS_CONST(SUCCESS))
    return 100;
  if (MODULE_FUNC(Memory, Arena, Create)(&arena, 256) != STATUS_CONST(SUCCESS))
    return 1;
  if (MODULE_FUNC(Memory, Arena, AllocBytes)(&arena, &raw, sizeof(int)) !=
          STATUS_CONST(SUCCESS) ||
      raw == NULL)
    return 19;
  if (MODULE_FUNC(Memory, Arena, AllocArray)(&arena, &rawArray, 2U,
                                             sizeof(int)) !=
          STATUS_CONST(SUCCESS) ||
      rawArray == NULL)
    return 20;
  if (MODULE_FUNC(Memory, Arena, AllocAligned)(&arena, &rawAligned, sizeof(int),
                                               _Alignof(int)) !=
          STATUS_CONST(SUCCESS) ||
      rawAligned == NULL)
    return 16;
  if (MODULE_FUNC(Memory, Arena, AllocArrayAligned)(
          &arena, &rawArrayAligned, 2U, sizeof(int), _Alignof(int)) !=
          STATUS_CONST(SUCCESS) ||
      rawArrayAligned == NULL)
    return 17;
  if (MODULE_FUNC(Memory, Arena, AllocArrayAligned)(
          &arena, &typedDirect, 1U, sizeof(int), _Alignof(int)) !=
          STATUS_CONST(SUCCESS) ||
      typedDirect == NULL)
    return 18;

  if (MODULE_FUNC(Memory, Arena, AllocArray)(&arena, &values, 4,
                                             sizeof(*values)) !=
      STATUS_CONST(SUCCESS))
    return 2;
  if (!values)
    return 3;

  if (MODULE_FUNC(Memory, Arena, AllocArray)(&arena, &byte, 1, sizeof(*byte)) !=
      STATUS_CONST(SUCCESS))
    return 4;
  if (MODULE_FUNC(Memory, Arena, AllocArrayAligned)(
          &arena, &aligned, 1, sizeof(*aligned),
          _Alignof(MemoryUtilities_Aligned)) != STATUS_CONST(SUCCESS))
    return 5;
  if (((uintptr_t)aligned % _Alignof(MemoryUtilities_Aligned)) != 0)
    return 6;

  savedOffset = MODULE_FUNC(Memory, Arena, Used)(&arena);
  values = (int *)(uintptr_t)1;
  if (MODULE_FUNC(Memory, Arena, AllocArray)(&arena, &values, SIZE_MAX,
                                             sizeof(*values)) !=
          STATUS_CONST(ARITHMETIC_OVERFLOW) ||
      values != (int *)(uintptr_t)1 ||
      MODULE_FUNC(Memory, Arena, Used)(&arena) != savedOffset)
    return 7;

  /* Save and restore (cannot restore forward past current offset) */
  size_t mark = 0;
  if (MODULE_FUNC(Memory, Arena, Save)(&arena, &mark) != STATUS_CONST(SUCCESS))
    return 22;
  void *extra = NULL;
  if (MODULE_FUNC(Memory, Arena, AllocBytes)(&arena, &extra, 32) !=
      STATUS_CONST(SUCCESS))
    return 23;
  if (MODULE_FUNC(Memory, Arena, Restore)(&arena, mark) !=
      STATUS_CONST(SUCCESS))
    return 24;
  if (MODULE_FUNC(Memory, Arena, Used)(&arena) != mark)
    return 25;
  if (MODULE_FUNC(Memory, Arena, Restore)(&arena, mark + 16U) !=
      STATUS_CONST(OUT_OF_RANGE))
    return 26;

  if (MODULE_FUNC(Memory, Arena, Reset)(&arena) != STATUS_CONST(SUCCESS))
    return 8;
  if (MODULE_FUNC(Memory, Arena, Destroy)(&arena) != STATUS_CONST(SUCCESS) ||
      arena.buffer)
    return 9;

  /* Unaligned CreateBuffer must still return properly aligned pointers */
  {
    uint8_t rawBacking[128];
    MODULE_TYPE(Memory, Arena) unalignedArena = {0};
    if (MODULE_FUNC(Memory, Arena, CreateBuffer)(
            &unalignedArena, rawBacking + 1U, sizeof(rawBacking) - 1U) !=
        STATUS_CONST(SUCCESS))
      return 27;
    void *alignedPtr = NULL;
    if (MODULE_FUNC(Memory, Arena, AllocAligned)(
            &unalignedArena, &alignedPtr, 8U, 8U) != STATUS_CONST(SUCCESS))
      return 28;
    if (((uintptr_t)alignedPtr % 8U) != 0U)
      return 29;
  }

  if (MODULE_FUNC(Algorithm, Swap, Bytes)(&left, &right, sizeof(left)) !=
      STATUS_CONST(SUCCESS))
    return 10;
  if (left != 2 || right != 1)
    return 11;
  if (MODULE_FUNC(Algorithm, Swap, Bytes)(&left, &left, sizeof(left)) !=
          STATUS_CONST(SUCCESS) ||
      left != 2)
    return 12;
  if (MODULE_FUNC(Algorithm, Swap, Bytes)(NULL, &right, sizeof(right)) !=
      STATUS_CONST(INVALID_ARGUMENT))
    return 13;
  if (MODULE_FUNC(Algorithm, Swap, Bytes)(NULL, NULL, 0) !=
      STATUS_CONST(SUCCESS))
    return 14;
  if (MODULE_FUNC(Algorithm, Swap, Bytes)(overlap, overlap + 1, 3U) !=
      STATUS_CONST(INVALID_ARGUMENT))
    return 21;

  MODULE_FUNC(Algorithm, Swap, int, Values)(&left, &right);
  return left == 1 && right == 2 ? 0 : 15;
}
