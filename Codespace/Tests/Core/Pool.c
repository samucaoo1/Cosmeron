#include "../../Cosmeron/Core/Memory/Pool.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct TestNode {
  int id;
  char name[28];
} TestNode;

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

static void TestOwnedPoolAndDoubleFree(void) {
  MODULE_TYPE(Memory, Pool) pool = {0};

  assert(MODULE_FUNC(Memory, Pool, Create)(&pool, 0U, 10U) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Memory, Pool, Create)(&pool, sizeof(TestNode), 0U) ==
         STATUS_CONST(INVALID_ARGUMENT));

  assert(MODULE_FUNC(Memory, Pool, Create)(&pool, sizeof(TestNode), 3U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Pool, Capacity)(&pool) == 3U);
  assert(MODULE_FUNC(Memory, Pool, Available)(&pool) == 3U);
  assert(MODULE_FUNC(Memory, Pool, Allocated)(&pool) == 0U);
  assert(MODULE_FUNC(Memory, Pool, ElementSize)(&pool) >= sizeof(TestNode));

  TestNode *n1 = NULL;
  TestNode *n2 = NULL;
  TestNode *n3 = NULL;
  void *sentinel = (void *)&pool;
  void *n4 = sentinel;

  assert(MODULE_FUNC(Memory, Pool, AllocZero)(&pool, &n1) ==
         STATUS_CONST(SUCCESS));
  assert(n1 != NULL);
  assert(n1->id == 0 && n1->name[0] == '\0');
  assert(MODULE_FUNC(Memory, Pool, Contains)(&pool, n1));

  assert(MODULE_FUNC(Memory, Pool, Alloc)(&pool, &n2) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Pool, Alloc)(&pool, &n3) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Pool, Available)(&pool) == 0U);

  /* Exhaustion must NOT overwrite outPointerObject */
  assert(MODULE_FUNC(Memory, Pool, Alloc)(&pool, &n4) ==
         STATUS_CONST(OUT_OF_MEMORY));
  assert(n4 == sentinel);

  /* Free n2 and reject double-free */
  void *savedN2 = n2;
  assert(MODULE_FUNC(Memory, Pool, FreePointer)(&pool, &n2) ==
         STATUS_CONST(SUCCESS));
  assert(n2 == NULL);
  assert(!MODULE_FUNC(Memory, Pool, Contains)(&pool, savedN2));
  assert(MODULE_FUNC(Memory, Pool, Free)(&pool, savedN2) ==
         STATUS_CONST(INVALID_ARGUMENT));

  /* Reallocating reuses freed slot */
  void *reused = NULL;
  assert(MODULE_FUNC(Memory, Pool, Alloc)(&pool, &reused) ==
         STATUS_CONST(SUCCESS));
  assert(reused == savedN2);

  /* Reset is O(1) and restores full capacity */
  assert(MODULE_FUNC(Memory, Pool, Reset)(&pool) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Pool, Allocated)(&pool) == 0U);
  assert(MODULE_FUNC(Memory, Pool, Available)(&pool) == 3U);
  assert(!MODULE_FUNC(Memory, Pool, Contains)(&pool, n1));

  assert(MODULE_FUNC(Memory, Pool, Destroy)(&pool) == STATUS_CONST(SUCCESS));
}

static void TestUnalignedCreateBuffer(void) {
  uint8_t rawBuffer[256] = {0};
  MODULE_TYPE(Memory, Pool) pool = {0};
  const size_t maxAlign = MODULE_IFUNC(Memory, MaxAlignment)();

  /* Intentionally pass unaligned pointer (rawBuffer + 1) */
  assert(MODULE_FUNC(Memory, Pool, CreateBuffer)(
             &pool, rawBuffer + 1U, sizeof(rawBuffer) - 1U, 32U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Pool, Capacity)(&pool) > 0U);

  void *p1 = NULL;
  void *p2 = NULL;
  assert(MODULE_FUNC(Memory, Pool, Alloc)(&pool, &p1) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Pool, Alloc)(&pool, &p2) ==
         STATUS_CONST(SUCCESS));
  assert((((uintptr_t)p1) % maxAlign) == 0U);
  assert((((uintptr_t)p2) % maxAlign) == 0U);
  assert(MODULE_FUNC(Memory, Pool, Contains)(&pool, p1));

  /* Free + double-free rejection on caller-owned buffer */
  assert(MODULE_FUNC(Memory, Pool, Free)(&pool, p1) == STATUS_CONST(SUCCESS));
  assert(!MODULE_FUNC(Memory, Pool, Contains)(&pool, p1));
  assert(MODULE_FUNC(Memory, Pool, Free)(&pool, p1) ==
         STATUS_CONST(INVALID_ARGUMENT));

  assert(MODULE_FUNC(Memory, Pool, Destroy)(&pool) == STATUS_CONST(SUCCESS));
}

static void TestConfigPoisonAndAllocator(void) {
  TrackingState ts = {0};
  MODULE_TYPE(Memory, Pool) pool = {0};
  MODULE_TYPE(Memory, Pool_Config) cfg = {
      .backingAllocator = MakeTrackingAllocator(&ts),
      .enableDebugPoison = true,
  };
  assert(MODULE_FUNC(Memory, Pool, CreateWithConfig)(&pool, 32U, 4U, &cfg) ==
         STATUS_CONST(SUCCESS));

  uint8_t *slot = NULL;
  assert(MODULE_FUNC(Memory, Pool, AllocZero)(&pool, &slot) ==
         STATUS_CONST(SUCCESS));
  memset(slot, 0x33, 32U);

  assert(MODULE_FUNC(Memory, Pool, Free)(&pool, slot) ==
         STATUS_CONST(SUCCESS));
  /* Bytes past PoolNode header must be poisoned with POOL_POISON_BYTE */
  for (size_t i = sizeof(MODULE_ITYPE(Memory, PoolNode)); i < 32U; ++i) {
    assert(slot[i] == MODULE_CONST(Memory, POOL_POISON_BYTE));
  }

  /* AsAllocator alignment & size checks */
  MODULE_TYPE(Memory, Allocator) alloc =
      MODULE_FUNC(Memory, Pool, AsAllocator)(&pool);
  void *p = NULL;
  assert(MODULE_FUNC(Memory, Allocator, AllocAligned)(&alloc, 16U, 64U, &p) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Memory, Allocator, Alloc)(&alloc, 128U, &p) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_FUNC(Memory, Allocator, Alloc)(&alloc, 16U, &p) ==
         STATUS_CONST(SUCCESS));
  MODULE_FUNC(Memory, Allocator, Free)(&alloc, p, 16U);

  assert(MODULE_FUNC(Memory, Pool, Destroy)(&pool) == STATUS_CONST(SUCCESS));
  assert(ts.allocCount == ts.freeCount);
  assert(ts.liveBytes == 0U);

  MODULE_TYPE(Memory, Pool) overflowPool = {0};
  assert(MODULE_FUNC(Memory, Pool, Create)(&overflowPool, SIZE_MAX, 1U) ==
         STATUS_CONST(ARITHMETIC_OVERFLOW));
}

int main(void) {
  TestOwnedPoolAndDoubleFree();
  TestUnalignedCreateBuffer();
  TestConfigPoisonAndAllocator();

  printf("Pool tests passed!\n");
  return 0;
}
