#include "../../Cosmeron/Core/Memory/Heap.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct TrackingState {
  size_t allocCount;
  size_t freeCount;
  size_t liveBytes;
} TrackingState;

static OPSTATUS TrackAlloc(void *context, size_t size, size_t alignment,
                           void **outPtr) {
  (void)alignment;
  TrackingState *st = (TrackingState *)context;
  void *p = malloc(size);
  if (!p) {
    return STATUS_CONST(OUT_OF_MEMORY);
  }
  st->allocCount++;
  st->liveBytes += size;
  *outPtr = p;
  return STATUS_CONST(SUCCESS);
}

static void TrackFree(void *context, void *ptr, size_t size) {
  TrackingState *st = (TrackingState *)context;
  if (!ptr) {
    return;
  }
  st->freeCount++;
  st->liveBytes = (st->liveBytes >= size) ? (st->liveBytes - size) : 0U;
  free(ptr);
}

static MODULE_TYPE(Memory, Allocator) MakeTrackingAllocator(TrackingState *st) {
  static const MODULE_TYPE(Memory, Allocator_Ops) ops = {
      .Alloc = TrackAlloc,
      .Realloc = NULL,
      .Free = TrackFree,
      .capabilities = MODULE_CONST(Memory, SUPPORTS_FREE),
  };
  MODULE_TYPE(Memory, Allocator) alloc = {
      .context = st,
      .ops = &ops,
  };
  return alloc;
}

static void TestConfigTrimAndPoison(void) {
  TrackingState ts = {0};
  MODULE_TYPE(Memory, Heap) heap = {0};
  MODULE_TYPE(Memory, Heap_Config) cfg = {
      .backingAllocator = MakeTrackingAllocator(&ts),
      .maxCachedFreePages = 16U,
      .enableDebugPoison = true,
  };
  assert(MODULE_FUNC(Memory, Heap, CreateWithConfig)(&heap, &cfg) ==
         STATUS_CONST(SUCCESS));

  void *keep = NULL;
  void *victim = NULL;
  assert(MODULE_FUNC(Memory, Heap, Alloc)(&heap, &keep, 32U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Heap, Alloc)(&heap, &victim, 32U) ==
         STATUS_CONST(SUCCESS));
  memset(victim, 0x11, 32U);

  /* Free victim: page remains active (keep is alive), victim bytes poisoned */
  assert(MODULE_FUNC(Memory, Heap, Free)(&heap, victim) ==
         STATUS_CONST(SUCCESS));
  for (size_t i = 0U; i < 32U; ++i) {
    assert(((const uint8_t *)victim)[i] ==
           MODULE_CONST(MEMORY, HEAP, POISON_BYTE));
  }

  /* Free keep: chunk is now empty and cached in freePages */
  assert(MODULE_FUNC(Memory, Heap, Free)(&heap, keep) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Heap, FreePageCount)(&heap) == 16U);

  /* Trim returns empty chunk to backingAllocator */
  assert(MODULE_FUNC(Memory, Heap, Trim)(&heap) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Heap, FreePageCount)(&heap) == 0U);
  assert(heap.chunks == NULL);

  assert(MODULE_FUNC(Memory, Heap, Destroy)(&heap) == STATUS_CONST(SUCCESS));
  assert(ts.allocCount == ts.freeCount);
  assert(ts.liveBytes == 0U);
}

static void TestReallocArrayResetStatsAndAlignment(void) {
  TrackingState ts = {0};
  MODULE_TYPE(Memory, Heap) heap = {0};
  MODULE_TYPE(Memory, Heap_Config) cfg = {
      .backingAllocator = MakeTrackingAllocator(&ts),
      .maxCachedFreePages = 16U,
  };
  assert(MODULE_FUNC(Memory, Heap, CreateWithConfig)(&heap, &cfg) ==
         STATUS_CONST(SUCCESS));

  /* O(1) SizeToClassIndex boundary checks */
  const size_t boundaries[] = {16U, 17U,  128U, 129U,  256U, 257U,
                               512U, 513U, 1024U, 1025U, 2048U};
  const size_t expected[] = {32U,  32U,  128U,  160U,  256U, 320U,
                             512U, 640U, 1024U, 1280U, 2048U};
  /* Note: 16U -> class 0 (16U) */
  for (size_t i = 0U; i < sizeof(boundaries) / sizeof(boundaries[0]); ++i) {
    void *p = NULL;
    void *base = NULL;
    size_t sz = 0U;
    assert(MODULE_FUNC(Memory, Heap, Alloc)(&heap, &p, boundaries[i]) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_FUNC(Memory, Heap, ResolvePointer)(&heap, p, &base, &sz));
    assert(sz == (i == 0U ? 16U : expected[i]));
    assert(MODULE_FUNC(Memory, Heap, Free)(&heap, p) == STATUS_CONST(SUCCESS));
  }

  /* Native Realloc: NULL -> Alloc, in-place same-class, cross-class */
  uint8_t *buf = NULL;
  assert(MODULE_FUNC(Memory, Heap, Realloc)(&heap, &buf, 20U) ==
         STATUS_CONST(SUCCESS));
  assert(buf != NULL);
  memset(buf, 0x7CU, 20U);

  uint8_t *samePtr = buf;
  assert(MODULE_FUNC(Memory, Heap, Realloc)(&heap, &buf, 30U) ==
         STATUS_CONST(SUCCESS));
  assert(buf == samePtr);

  assert(MODULE_FUNC(Memory, Heap, Realloc)(&heap, &buf, 100U) ==
         STATUS_CONST(SUCCESS));
  assert(buf != samePtr);
  for (size_t i = 0U; i < 20U; ++i) {
    assert(buf[i] == 0x7CU);
  }

  /* AllocArray + overflow check */
  uint32_t *arr = NULL;
  assert(MODULE_FUNC(Memory, Heap, AllocArray)(&heap, &arr, 10U,
                                               sizeof(uint32_t)) ==
         STATUS_CONST(SUCCESS));
  assert(arr != NULL);
  void *overflowPtr = NULL;
  assert(MODULE_FUNC(Memory, Heap, AllocArray)(&heap, &overflowPtr, SIZE_MAX,
                                               sizeof(uint32_t)) ==
         STATUS_CONST(ARITHMETIC_OVERFLOW));

  /* Large object + Stats */
  void *large = NULL;
  assert(MODULE_FUNC(Memory, Heap, Alloc)(&heap, &large, 4096U) ==
         STATUS_CONST(SUCCESS));
  MODULE_TYPE(Memory, Heap_Stats) st = MODULE_FUNC(Memory, Heap, Stats)(&heap);
  assert(st.largeObjectCount == 1U);
  assert(st.liveBytes > 0U);
  assert(st.pageCount > 0U);

  /* Alignment validation via Allocator interface */
  MODULE_TYPE(Memory, Allocator) alloc =
      MODULE_FUNC(Memory, Heap, AsAllocator)(&heap);
  void *overAligned = NULL;
  assert(MODULE_FUNC(Memory, Allocator, AllocAligned)(
             &alloc, 32U, 64U, &overAligned) == STATUS_CONST(INVALID_ARGUMENT));

  /* Bulk Reset reclaims large objects and resets small pages to freePages */
  assert(MODULE_FUNC(Memory, Heap, Reset)(&heap) == STATUS_CONST(SUCCESS));
  st = MODULE_FUNC(Memory, Heap, Stats)(&heap);
  assert(st.liveBytes == 0U);
  assert(st.pageCount == 0U);
  assert(st.largeObjectCount == 0U);
  assert(!MODULE_FUNC(Memory, Heap, Contains)(&heap, buf));
  assert(!MODULE_FUNC(Memory, Heap, Contains)(&heap, large));

  assert(MODULE_FUNC(Memory, Heap, Destroy)(&heap) == STATUS_CONST(SUCCESS));
  assert(ts.allocCount == ts.freeCount);
  assert(ts.liveBytes == 0U);
}

int main(void) {
  MODULE_TYPE(Memory, Heap) heap = {0};
  assert(MODULE_FUNC(Memory, Heap, Create)(&heap) == STATUS_CONST(SUCCESS));

  /* Test 1: Small Allocation in size class 32 + Contains */
  void *p1 = NULL;
  assert(MODULE_FUNC(Memory, Heap, Alloc)(&heap, &p1, 24U) ==
         STATUS_CONST(SUCCESS));
  assert(p1 != NULL);
  assert(MODULE_FUNC(Memory, Heap, Contains)(&heap, p1));
  assert(MODULE_FUNC(Memory, Heap, LiveBytes)(&heap) == 32U);
  assert(MODULE_FUNC(Memory, Heap, PageCount)(&heap) == 1U);

  /* Test 2: Interior pointer resolution */
  void *interior = (void *)((uintptr_t)p1 + 8U);
  void *resolvedBase = NULL;
  size_t resolvedSize = 0U;
  assert(MODULE_FUNC(Memory, Heap, ResolvePointer)(
      &heap, interior, &resolvedBase, &resolvedSize));
  assert(resolvedBase == p1);
  assert(resolvedSize == 32U);

  /* Test 3: Large Allocation (> 2048 bytes) + interior pointer resolution */
  void *pLarge = NULL;
  assert(MODULE_FUNC(Memory, Heap, Alloc)(&heap, &pLarge, 5000U) ==
         STATUS_CONST(SUCCESS));
  assert(pLarge != NULL);
  assert(MODULE_FUNC(Memory, Heap, Contains)(&heap, pLarge));

  void *largeInterior = (void *)((uintptr_t)pLarge + 1024U);
  assert(MODULE_FUNC(Memory, Heap, ResolvePointer)(
      &heap, largeInterior, &resolvedBase, &resolvedSize));
  assert(resolvedBase == pLarge);
  assert(resolvedSize == 5000U);

  /* Test 4: Free & FreePointer + empty page recycling */
  void *savedP1 = p1;
  assert(MODULE_FUNC(Memory, Heap, FreePointer)(&heap, &p1) ==
         STATUS_CONST(SUCCESS));
  assert(p1 == NULL);
  assert(!MODULE_FUNC(Memory, Heap, Contains)(&heap, savedP1));
  assert(MODULE_FUNC(Memory, Heap, Free)(&heap, pLarge) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_FUNC(Memory, Heap, Contains)(&heap, pLarge));
  assert(MODULE_FUNC(Memory, Heap, LiveBytes)(&heap) == 0U);
  assert(MODULE_FUNC(Memory, Heap, PageCount)(&heap) == 0U);
  assert(heap.freePages != NULL);

  /* Reuse recycled page from freePages without allocating another chunk */
  void *p2 = NULL;
  MODULE_ITYPE(Memory, HeapChunk) *initialChunk = heap.chunks;
  assert(MODULE_FUNC(Memory, Heap, Alloc)(&heap, &p2, 64U) ==
         STATUS_CONST(SUCCESS));
  assert(p2 != NULL);
  assert(heap.chunks == initialChunk);
  assert(MODULE_FUNC(Memory, Heap, PageCount)(&heap) == 1U);
  assert(MODULE_FUNC(Memory, Heap, FreePointer)(&heap, &p2) ==
         STATUS_CONST(SUCCESS));

  /* Test 5: AsAllocator (Alloc, Realloc, Free) */
  MODULE_TYPE(Memory, Allocator) alloc =
      MODULE_FUNC(Memory, Heap, AsAllocator)(&heap);
  assert(MODULE_FUNC(Memory, Allocator, IsValid)(&alloc));

  void *buf = NULL;
  assert(MODULE_FUNC(Memory, Allocator, Alloc)(&alloc, 32U, &buf) ==
         STATUS_CONST(SUCCESS));
  memset(buf, 0x5AU, 32U);

  void *grown = NULL;
  assert(MODULE_FUNC(Memory, Allocator, Realloc)(&alloc, buf, 32U, 128U,
                                                 &grown) ==
         STATUS_CONST(SUCCESS));
  assert(grown != NULL);
  for (size_t i = 0U; i < 32U; ++i) {
    assert(((const uint8_t *)grown)[i] == 0x5AU);
  }
  assert(!MODULE_FUNC(Memory, Heap, Contains)(&heap, buf));
  assert(MODULE_FUNC(Memory, Heap, Contains)(&heap, grown));
  MODULE_FUNC(Memory, Allocator, Free)(&alloc, grown, 128U);
  assert(MODULE_FUNC(Memory, Heap, LiveBytes)(&heap) == 0U);

  /* Test 6: Error contracts & Destroy */
  assert(MODULE_FUNC(Memory, Heap, Alloc)(&heap, &p1, 0U) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Memory, Heap, AllocLarge)(&heap, &p1, SIZE_MAX) ==
         STATUS_CONST(ARITHMETIC_OVERFLOW));
  assert(MODULE_FUNC(Memory, Heap, Free)(&heap, NULL) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Memory, Heap, Destroy)(&heap) == STATUS_CONST(SUCCESS));

  TestConfigTrimAndPoison();
  TestReallocArrayResetStatsAndAlignment();

  printf("Heap tests passed!\n");
  return 0;
}
