#include "../../Cosmeron/Core/Memory/Collector.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ========================================================================== */
/* 1. Tracking Backing Allocator                                              */
/* ========================================================================== */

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

/* ========================================================================== */
/* 2. Test Types & Callbacks                                                  */
/* ========================================================================== */

typedef struct TestNode {
  struct TestNode *next;
  int value;
} TestNode;

typedef struct AltSmall {
  void *ptr;
  uint32_t tag;
} AltSmall;

typedef struct DynamicBox {
  void **items;
  size_t count;
} DynamicBox;

static void TraceDynamicBox(void *visitor, void *object, void *context) {
  (void)context;
  MODULE_TYPE(Memory, Collector) *gc = (MODULE_TYPE(Memory, Collector) *)visitor;
  DynamicBox *box = (DynamicBox *)object;
  for (size_t i = 0U; i < box->count; ++i) {
    if (box->items && box->items[i]) {
      MODULE_FUNC(Memory, Collector, Mark)(gc, box->items[i]);
    }
  }
}

static int g_finalizerLog[16];
static size_t g_finalizerLogCount = 0U;
static int g_finSubgraphValue = 0;

static void OnOrderedFinalize(void *object, void *context) {
  (void)context;
  TestNode *node = (TestNode *)object;
  if (g_finalizerLogCount < 16U) {
    g_finalizerLog[g_finalizerLogCount++] = node->value;
  }
  if (node->next) {
    g_finSubgraphValue = node->next->value;
  }
}

/* ========================================================================== */
/* 3. Individual Tests                                                        */
/* ========================================================================== */

static void TestPreciseScopesAndHybridTypes(void) {
  TrackingState ts = {0};
  MODULE_TYPE(Memory, Collector) gc = {0};
  MODULE_TYPE(Memory, Collector_Config) cfg = {
      .backingAllocator = MakeTrackingAllocator(&ts),
      .stackBottom = NULL,
      .initialThreshold = 0U,
      .growthPercent = 0U,
      .maxCachedFreePages = 4U,
  };
  assert(MODULE_FUNC(Memory, Collector, CreateWithConfig)(&gc, &cfg) ==
         STATUS_CONST(SUCCESS));

  /* Register two distinct 32-byte types to verify page sharing */
  uint16_t nodeTypeId = 0U;
  MODULE_TYPE(Memory, Collector_Descriptor) nodeDesc = {
      .size = sizeof(TestNode),
      .pointerBitmap = MEMORY_COLLECTOR_FIELD_BIT(TestNode, next),
  };
  assert(MODULE_FUNC(Memory, Collector, RegisterType)(&gc, &nodeDesc,
                                                      &nodeTypeId) ==
         STATUS_CONST(SUCCESS));

  uint16_t altTypeId = 0U;
  MODULE_TYPE(Memory, Collector_Descriptor) altDesc = {
      .size = sizeof(AltSmall),
      .pointerBitmap = MEMORY_COLLECTOR_FIELD_BIT(AltSmall, ptr),
  };
  assert(MODULE_FUNC(Memory, Collector, RegisterType)(&gc, &altDesc,
                                                      &altTypeId) ==
         STATUS_CONST(SUCCESS));

  uint16_t boxTypeId = 0U;
  MODULE_TYPE(Memory, Collector_Descriptor) boxDesc = {
      .size = sizeof(DynamicBox),
      .pointerBitmap = MEMORY_COLLECTOR_FIELD_BIT(DynamicBox, items),
      .trace = MEMORY_COLLECTOR_TRACE_BIND(TraceDynamicBox, NULL),
  };
  assert(MODULE_FUNC(Memory, Collector, RegisterType)(&gc, &boxDesc,
                                                      &boxTypeId) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Memory, Collector_RootScope) scope = {0};
  assert(MODULE_FUNC(Memory, Collector, EnterScope)(&gc, &scope) ==
         STATUS_CONST(SUCCESS));

  /* Test > 16 roots in scope (overflowSlots) */
  TestNode *manyRoots[20] = {0};
  for (size_t i = 0U; i < 20U; ++i) {
    assert(MODULE_FUNC(Memory, Collector, AllocTyped)(&gc, &manyRoots[i],
                                                      nodeTypeId) ==
           STATUS_CONST(SUCCESS));
    manyRoots[i]->value = (int)(i + 1U);
    assert(MODULE_FUNC(Memory, Collector, ScopePush)(&gc, &scope,
                                                     &manyRoots[i]) ==
           STATUS_CONST(SUCCESS));
  }

  AltSmall *alt = NULL;
  assert(MODULE_FUNC(Memory, Collector, AllocTyped)(&gc, &alt, altTypeId) ==
         STATUS_CONST(SUCCESS));
  alt->tag = 0xCAFEBABEULL;
  assert(MODULE_FUNC(Memory, Collector, ScopePush)(&gc, &scope, &alt) ==
         STATUS_CONST(SUCCESS));

  /* Node and AltSmall share the same 32-byte size class page */
  assert(MODULE_FUNC(Memory, Collector, Stats)(&gc).pageCount == 1U);

  /* Custom trace delegate + cycle graph A <-> B */
  DynamicBox *box = NULL;
  assert(MODULE_FUNC(Memory, Collector, AllocTyped)(&gc, &box, boxTypeId) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, ScopePush)(&gc, &scope, &box) ==
         STATUS_CONST(SUCCESS));

  box->count = 2U;
  assert(MODULE_FUNC(Memory, Collector, AllocAtomic)(
             &gc, &box->items, sizeof(void *) * 2U) == STATUS_CONST(SUCCESS));

  TestNode *cycA = NULL;
  TestNode *cycB = NULL;
  assert(MODULE_FUNC(Memory, Collector, AllocTyped)(&gc, &cycA, nodeTypeId) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, AllocTyped)(&gc, &cycB, nodeTypeId) ==
         STATUS_CONST(SUCCESS));
  cycA->value = 111;
  cycB->value = 222;
  cycA->next = cycB;
  cycB->next = cycA;
  box->items[0] = cycA;
  box->items[1] = NULL;

  /* Unrooted conservative + atomic allocations */
  void *deadCons = NULL;
  char *deadAtom = NULL;
  assert(MODULE_FUNC(Memory, Collector, Alloc)(&gc, &deadCons, 64U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, AllocAtomic)(&gc, &deadAtom, 128U) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));

  /* Rooted graph + cycles survive; unrooted objects on activePages are swept */
  assert(MODULE_FUNC(Memory, Collector, Contains)(&gc, cycA));
  assert(MODULE_FUNC(Memory, Collector, Contains)(&gc, cycB));
  assert(!MODULE_FUNC(Memory, Collector, Contains)(&gc, deadCons));
  assert(!MODULE_FUNC(Memory, Collector, Contains)(&gc, deadAtom));
  assert(cycA->next == cycB && cycB->next == cycA);
  for (size_t i = 0U; i < 20U; ++i) {
    assert(manyRoots[i]->value == (int)(i + 1U));
  }

  /* Leave scope -> everything becomes unreachable and is swept */
  assert(MODULE_FUNC(Memory, Collector, LeaveScope)(&gc, &scope) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, LiveBytes)(&gc) == 0U);
  assert(MODULE_FUNC(Memory, Collector, Stats)(&gc).pageCount == 0U);
  /* maxCachedFreePages (4) < PAGES_PER_CHUNK (16), so empty chunk is reclaimed */
  assert(MODULE_FUNC(Memory, Collector, Stats)(&gc).freePageCount == 0U);
  assert(gc.chunks == NULL);

  assert(MODULE_FUNC(Memory, Collector, Destroy)(&gc) == STATUS_CONST(SUCCESS));
  assert(ts.allocCount == ts.freeCount);
  assert(ts.liveBytes == 0U);
}

static void TestLargeObjectsWeakRefsAndFinalizers(void) {
  TrackingState ts = {0};
  MODULE_TYPE(Memory, Collector) gc = {0};
  MODULE_TYPE(Memory, Collector_Config) cfg = {
      .backingAllocator = MakeTrackingAllocator(&ts),
      .maxCachedFreePages = 2U,
  };
  assert(MODULE_FUNC(Memory, Collector, CreateWithConfig)(&gc, &cfg) ==
         STATUS_CONST(SUCCESS));

  /* Register type with type-level finalizer */
  g_finalizerLogCount = 0U;
  g_finSubgraphValue = 0;

  uint16_t finNodeTypeId = 0U;
  MODULE_TYPE(Memory, Collector_Descriptor) finDesc = {
      .size = sizeof(TestNode),
      .pointerBitmap = MEMORY_COLLECTOR_FIELD_BIT(TestNode, next),
      .finalizer = MEMORY_COLLECTOR_FINALIZER_BIND(OnOrderedFinalize, NULL),
  };
  assert(MODULE_FUNC(Memory, Collector, RegisterType)(&gc, &finDesc,
                                                      &finNodeTypeId) ==
         STATUS_CONST(SUCCESS));

  /* Large object allocation + interior pointer Contains */
  uint8_t *largeBuf = NULL;
  assert(MODULE_FUNC(Memory, Collector, AllocAtomic)(&gc, &largeBuf, 8192U) ==
         STATUS_CONST(SUCCESS));
  largeBuf[4096] = 0x5AU;
  assert(MODULE_FUNC(Memory, Collector, Contains)(&gc, largeBuf + 4096));
  assert(MODULE_FUNC(Memory, Collector, Stats)(&gc).largeObjectCount == 1U);

  /* PinRoot keeps largeBuf alive across first Collect */
  assert(MODULE_FUNC(Memory, Collector, PinRoot)(&gc, &largeBuf) ==
         STATUS_CONST(SUCCESS));

  /* WeakRef to pinned largeBuf */
  MODULE_TYPE(Memory, Collector_WeakRef) weakLarge = {0};
  assert(MODULE_FUNC(Memory, Collector, CreateWeakRef)(&gc, largeBuf,
                                                       &weakLarge) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, LockWeakRef)(&gc, &weakLarge) ==
         largeBuf);

  /* Finalizer order & subgraph resurrection test */
  TestNode *n1 = NULL;
  TestNode *n2 = NULL;
  TestNode *child = NULL;
  assert(MODULE_FUNC(Memory, Collector, AllocTyped)(&gc, &n1, finNodeTypeId) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, AllocTyped)(&gc, &n2, finNodeTypeId) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, AllocTyped)(&gc, &child,
                                                    finNodeTypeId) ==
         STATUS_CONST(SUCCESS));
  n1->value = 10;
  n2->value = 20;
  child->value = 777;
  n1->next = child;
  /* Unset finalizer on child so only n1 and n2 run */
  assert(MODULE_FUNC(Memory, Collector, UnsetFinalizer)(&gc, child) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Memory, Collector_WeakRef) weakN1 = {0};
  assert(MODULE_FUNC(Memory, Collector, CreateWeakRef)(&gc, n1, &weakN1) ==
         STATUS_CONST(SUCCESS));

  /* Collect: largeBuf survives, n1 & n2 finalize in reverse order (20 then 10) */
  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, LockWeakRef)(&gc, &weakLarge) ==
         largeBuf);
  assert(MODULE_FUNC(Memory, Collector, LockWeakRef)(&gc, &weakN1) == NULL);
  assert(g_finalizerLogCount == 2U);
  assert(g_finalizerLog[0] == 20);
  assert(g_finalizerLog[1] == 10);
  assert(g_finSubgraphValue == 777);

  /* Release weakN1 and test ABA generation protection */
  MODULE_TYPE(Memory, Collector_WeakRef) staleCopy = weakN1;
  assert(MODULE_FUNC(Memory, Collector, ReleaseWeakRef)(&gc, &weakN1) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, LockWeakRef)(&gc, &staleCopy) == NULL);

  MODULE_TYPE(Memory, Collector_WeakRef) reusedWeak = {0};
  assert(MODULE_FUNC(Memory, Collector, CreateWeakRef)(&gc, largeBuf,
                                                       &reusedWeak) ==
         STATUS_CONST(SUCCESS));
  assert(reusedWeak.slotIndex == staleCopy.slotIndex);
  assert(reusedWeak.generation != staleCopy.generation);
  assert(MODULE_FUNC(Memory, Collector, LockWeakRef)(&gc, &staleCopy) == NULL);
  assert(MODULE_FUNC(Memory, Collector, LockWeakRef)(&gc, &reusedWeak) ==
         largeBuf);

  /* Unpin largeBuf and collect -> radix unmapped, largeObjectCount == 0 */
  assert(MODULE_FUNC(Memory, Collector, UnpinRoot)(&gc, &largeBuf) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));
  assert(!MODULE_FUNC(Memory, Collector, Contains)(&gc, largeBuf + 4096));
  assert(MODULE_FUNC(Memory, Collector, Stats)(&gc).largeObjectCount == 0U);
  assert(MODULE_FUNC(Memory, Collector, LockWeakRef)(&gc, &reusedWeak) == NULL);

  assert(MODULE_FUNC(Memory, Collector, ReleaseWeakRef)(&gc, &weakLarge) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, ReleaseWeakRef)(&gc, &reusedWeak) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Memory, Collector, Destroy)(&gc) == STATUS_CONST(SUCCESS));
  assert(ts.allocCount == ts.freeCount);
  assert(ts.liveBytes == 0U);
}

static void TestAsAllocatorReallocAndPause(void) {
  TrackingState ts = {0};
  MODULE_TYPE(Memory, Collector) gc = {0};
  MODULE_TYPE(Memory, Collector_Config) cfg = {
      .backingAllocator = MakeTrackingAllocator(&ts),
  };
  assert(MODULE_FUNC(Memory, Collector, CreateWithConfig)(&gc, &cfg) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Memory, Allocator) alloc =
      MODULE_FUNC(Memory, Collector, AsAllocator)(&gc);
  assert(MODULE_FUNC(Memory, Allocator, IsValid)(&alloc));

  void *buf = NULL;
  assert(MODULE_FUNC(Memory, Allocator, Alloc)(&alloc, 32U, &buf) ==
         STATUS_CONST(SUCCESS));
  memset(buf, 0xAB, 32U);

  /* Grow via Realloc */
  void *grown = NULL;
  assert(MODULE_FUNC(Memory, Allocator, Realloc)(&alloc, buf, 32U, 128U,
                                                 &grown) ==
         STATUS_CONST(SUCCESS));
  assert(grown != NULL);
  for (size_t i = 0U; i < 32U; ++i) {
    assert(((const uint8_t *)grown)[i] == 0xABU);
  }

  /* Pause prevents collection */
  assert(MODULE_FUNC(Memory, Collector, PinRoot)(&gc, &grown) ==
         STATUS_CONST(SUCCESS));
  MODULE_FUNC(Memory, Collector, Pause)(&gc);
  assert(MODULE_FUNC(Memory, Collector, IsPaused)(&gc));
  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, Stats)(&gc).collectionsCount == 0U);
  MODULE_FUNC(Memory, Collector, Resume)(&gc);
  assert(!MODULE_FUNC(Memory, Collector, IsPaused)(&gc));

  /* Collect now sweeps old 32-byte block while keeping grown 128-byte block */
  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, Stats)(&gc).collectionsCount == 1U);
  assert(!MODULE_FUNC(Memory, Collector, Contains)(&gc, buf));
  assert(MODULE_FUNC(Memory, Collector, Contains)(&gc, grown));

  assert(MODULE_FUNC(Memory, Collector, Destroy)(&gc) == STATUS_CONST(SUCCESS));
  assert(ts.allocCount == ts.freeCount);
  assert(ts.liveBytes == 0U);
}

#if !defined(__SANITIZE_ADDRESS__)
static void TestOptInConservativeStackScan(const void *stackBottom) {
  MODULE_TYPE(Memory, Collector) gc = {0};
  assert(MODULE_FUNC(Memory, Collector, Create)(&gc) == STATUS_CONST(SUCCESS));
  MODULE_FUNC(Memory, Collector, SetStackBottom)(&gc, stackBottom);

  int *localPtr = NULL;
  assert(MODULE_FUNC(Memory, Collector, AllocAtomic)(&gc, &localPtr,
                                                     sizeof(int)) ==
         STATUS_CONST(SUCCESS));
  *localPtr = 4242;

  /* localPtr is on the stack and must survive without explicit rooting */
  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, Contains)(&gc, localPtr));
  assert(*localPtr == 4242);

  assert(MODULE_FUNC(Memory, Collector, Destroy)(&gc) == STATUS_CONST(SUCCESS));
}
#endif

static void TestLazySweepAndStep(void) {
  TrackingState ts = {0};
  MODULE_TYPE(Memory, Collector) gc = {0};
  MODULE_TYPE(Memory, Collector_Config) cfg = {
      .backingAllocator = MakeTrackingAllocator(&ts),
      .maxCachedFreePages = 16U,
      .enableLazySweep = true,
  };
  assert(MODULE_FUNC(Memory, Collector, CreateWithConfig)(&gc, &cfg) ==
         STATUS_CONST(SUCCESS));

  /* Allocate across 3 distinct size classes (16B, 64B, 256B) -> 1 chunk */
  void *live16 = NULL;
  void *dead16 = NULL;
  void *dead64 = NULL;
  void *dead256 = NULL;
  assert(MODULE_FUNC(Memory, Collector, AllocAtomic)(&gc, &live16, 16U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, AllocAtomic)(&gc, &dead16, 16U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, AllocAtomic)(&gc, &dead64, 64U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, AllocAtomic)(&gc, &dead256, 256U) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Memory, Collector, PinRoot)(&gc, &live16) ==
         STATUS_CONST(SUCCESS));

  /* Lazy collect enqueues pages without sweeping them immediately */
  assert(MODULE_FUNC(Memory, Collector, CollectLazy)(&gc) ==
         STATUS_CONST(SUCCESS));
  MODULE_TYPE(Memory, Collector_Stats) st =
      MODULE_FUNC(Memory, Collector, Stats)(&gc);
  assert(st.pendingSweepPages == 3U);
  assert(MODULE_FUNC(Memory, Collector, Contains)(&gc, live16));
  assert(!MODULE_FUNC(Memory, Collector, Contains)(&gc, dead16));
  assert(!MODULE_FUNC(Memory, Collector, Contains)(&gc, dead64));

  /* Step sweep 1 page at a time */
  size_t swept = 0U;
  assert(MODULE_FUNC(Memory, Collector, SweepStep)(&gc, 1U, &swept) ==
         STATUS_CONST(SUCCESS));
  assert(swept == 1U);
  assert(MODULE_FUNC(Memory, Collector, Stats)(&gc).pendingSweepPages == 2U);

  /* Allocating in size class 16 triggers on-demand sweep if needed */
  void *reuse16 = NULL;
  assert(MODULE_FUNC(Memory, Collector, AllocAtomic)(&gc, &reuse16, 16U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, Contains)(&gc, reuse16));

  /* Finish remaining sweep pages */
  assert(MODULE_FUNC(Memory, Collector, FinishSweep)(&gc) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, Stats)(&gc).pendingSweepPages == 0U);

  /* Unpin all and do a final Collect to verify LiveBytes == 0 */
  assert(MODULE_FUNC(Memory, Collector, UnpinRoot)(&gc, &live16) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, LiveBytes)(&gc) == 0U);

  assert(MODULE_FUNC(Memory, Collector, Destroy)(&gc) == STATUS_CONST(SUCCESS));
  assert(ts.allocCount == ts.freeCount);
  assert(ts.liveBytes == 0U);
}

static size_t g_telemetryCalls = 0U;
static size_t g_telemetryLastReclaimed = 0U;

static void OnCollectorTelemetry(
    const MODULE_TYPE(Memory, Collector_Stats) *stats, void *context) {
  (void)context;
  g_telemetryCalls++;
  g_telemetryLastReclaimed = stats->lastReclaimedBytes;
}

static void TestDebugPoisonAndTelemetry(void) {
  TrackingState ts = {0};
  g_telemetryCalls = 0U;
  g_telemetryLastReclaimed = 0U;

  MODULE_TYPE(Memory, Collector) gc = {0};
  MODULE_TYPE(Memory, Collector_Config) cfg = {
      .backingAllocator = MakeTrackingAllocator(&ts),
      .maxCachedFreePages = 16U,
      .enableDebugPoison = true,
      .onCollect = MEMORY_COLLECTOR_TELEMETRY_BIND(OnCollectorTelemetry, NULL),
  };
  assert(MODULE_FUNC(Memory, Collector, CreateWithConfig)(&gc, &cfg) ==
         STATUS_CONST(SUCCESS));

  void *liveCell = NULL;
  void *deadCell = NULL;
  assert(MODULE_FUNC(Memory, Collector, AllocAtomic)(&gc, &liveCell, 32U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, AllocAtomic)(&gc, &deadCell, 32U) ==
         STATUS_CONST(SUCCESS));
  memset(deadCell, 0x22, 32U);

  assert(MODULE_FUNC(Memory, Collector, PinRoot)(&gc, &liveCell) ==
         STATUS_CONST(SUCCESS));

  /* Collect: liveCell keeps page alive; deadCell is swept and poisoned */
  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));
  assert(g_telemetryCalls == 1U);
  assert(g_telemetryLastReclaimed == 32U);
  for (size_t i = 0U; i < 32U; ++i) {
    assert(((const uint8_t *)deadCell)[i] ==
           MODULE_CONST(Memory, POISON_BYTE));
  }

  /* Clear telemetry callback at runtime */
  MEMORY_COLLECTOR_TELEMETRY_DELEGATE emptyCb = DELEGATE_EMPTY;
  MODULE_FUNC(Memory, Collector, SetTelemetryCallback)(&gc, emptyCb);
  assert(MODULE_FUNC(Memory, Collector, UnpinRoot)(&gc, &liveCell) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));
  assert(g_telemetryCalls == 1U);
  assert(MODULE_FUNC(Memory, Collector, LiveBytes)(&gc) == 0U);

  assert(MODULE_FUNC(Memory, Collector, Destroy)(&gc) == STATUS_CONST(SUCCESS));
  assert(ts.allocCount == ts.freeCount);
  assert(ts.liveBytes == 0U);
}

static void TestAdaptivePinnedRootsHash(void) {
  TrackingState ts = {0};
  MODULE_TYPE(Memory, Collector) gc = {0};
  MODULE_TYPE(Memory, Collector_Config) cfg = {
      .backingAllocator = MakeTrackingAllocator(&ts),
      .maxCachedFreePages = 16U,
  };
  assert(MODULE_FUNC(Memory, Collector, CreateWithConfig)(&gc, &cfg) ==
         STATUS_CONST(SUCCESS));

  void *roots[200] = {0};
  for (size_t i = 0U; i < 200U; ++i) {
    assert(MODULE_FUNC(Memory, Collector, AllocAtomic)(&gc, &roots[i], 16U) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_FUNC(Memory, Collector, PinRoot)(&gc, &roots[i]) ==
           STATUS_CONST(SUCCESS));
    if (i < MODULE_CONST(Memory, PINNED_ROOT_HASH_THRESHOLD) - 1U) {
      assert(gc.pinnedRootIndex == NULL);
    }
  }
  assert(gc.pinnedRootIndex != NULL);
  assert(gc.pinnedRootCount == 200U);

  /* Idempotent re-pin */
  assert(MODULE_FUNC(Memory, Collector, PinRoot)(&gc, &roots[42]) ==
         STATUS_CONST(SUCCESS));
  assert(gc.pinnedRootCount == 200U);

  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));
  for (size_t i = 0U; i < 200U; ++i) {
    assert(MODULE_FUNC(Memory, Collector, Contains)(&gc, roots[i]));
  }

  /* Unpin 100 alternating roots -> swap-with-last + tombstones */
  for (size_t i = 0U; i < 200U; i += 2U) {
    assert(MODULE_FUNC(Memory, Collector, UnpinRoot)(&gc, &roots[i]) ==
           STATUS_CONST(SUCCESS));
  }
  assert(gc.pinnedRootCount == 100U);

  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));
  for (size_t i = 0U; i < 200U; ++i) {
    if ((i % 2U) == 0U) {
      assert(!MODULE_FUNC(Memory, Collector, Contains)(&gc, roots[i]));
    } else {
      assert(MODULE_FUNC(Memory, Collector, Contains)(&gc, roots[i]));
    }
  }

  /* Unpin remaining 100 roots and verify hysteresis downgrade */
  for (size_t i = 1U; i < 200U; i += 2U) {
    assert(MODULE_FUNC(Memory, Collector, UnpinRoot)(&gc, &roots[i]) ==
           STATUS_CONST(SUCCESS));
    if (gc.pinnedRootCount >
        MODULE_CONST(Memory, PINNED_ROOT_HASH_DOWNGRADE_THRESHOLD)) {
      assert(gc.pinnedRootIndex != NULL);
    } else {
      assert(gc.pinnedRootIndex == NULL);
    }
  }
  assert(gc.pinnedRootCount == 0U);
  assert(gc.pinnedRootIndex == NULL);

  /* Re-promote back to hash mode and clean up */
  for (size_t i = 0U; i < 70U; ++i) {
    assert(MODULE_FUNC(Memory, Collector, PinRoot)(&gc, &roots[i]) ==
           STATUS_CONST(SUCCESS));
  }
  assert(gc.pinnedRootIndex != NULL);
  for (size_t i = 0U; i < 70U; ++i) {
    assert(MODULE_FUNC(Memory, Collector, UnpinRoot)(&gc, &roots[i]) ==
           STATUS_CONST(SUCCESS));
  }
  assert(gc.pinnedRootCount == 0U);
  assert(gc.pinnedRootIndex == NULL);

  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, LiveBytes)(&gc) == 0U);

  assert(MODULE_FUNC(Memory, Collector, Destroy)(&gc) == STATUS_CONST(SUCCESS));
  assert(ts.allocCount == ts.freeCount);
  assert(ts.liveBytes == 0U);
}

static void TestErrorContracts(void) {
  MODULE_TYPE(Memory, Collector) gc = {0};
  void *ptr = NULL;
  uint16_t typeId = 0U;
  MODULE_TYPE(Memory, Collector_WeakRef) weak = {0};

  /* Uninitialized collector rejects operations */
  assert(MODULE_FUNC(Memory, Collector, Alloc)(&gc, &ptr, 16U) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Memory, Collector, Collect)(&gc) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Memory, Collector, Destroy)(&gc) ==
         STATUS_CONST(INVALID_ARGUMENT));

  assert(MODULE_FUNC(Memory, Collector, Create)(&gc) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Collector, Alloc)(&gc, &ptr, 0U) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Memory, Collector, AllocTyped)(&gc, &ptr, 999U) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Memory, Collector, RegisterType)(&gc, NULL, &typeId) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Memory, Collector, CreateWeakRef)(&gc, &gc, &weak) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Memory, Collector, Destroy)(&gc) == STATUS_CONST(SUCCESS));
}

int main(void) {
  volatile int stackAnchor = 0;
  TestPreciseScopesAndHybridTypes();
  TestLargeObjectsWeakRefsAndFinalizers();
  TestAsAllocatorReallocAndPause();
  TestLazySweepAndStep();
  TestDebugPoisonAndTelemetry();
  TestAdaptivePinnedRootsHash();
#if !defined(__SANITIZE_ADDRESS__)
  TestOptInConservativeStackScan((const void *)&stackAnchor);
#else
  (void)stackAnchor;
#endif
  TestErrorContracts();

  printf("Collector tests passed!\n");
  return 0;
}
