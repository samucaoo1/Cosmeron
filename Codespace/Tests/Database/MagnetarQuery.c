#include "../../Cosmeron/Modules/Database/Database.h"
#include "../../Cosmeron/Modules/Database/Magnetar/Table.def"
#include "../../Cosmeron/Modules/Database/Magnetar/Query.def"
#include "../../Cosmeron/Modules/File/File.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if OS_WINDOWS
#include <windows.h>
#elif !OS_WASI
#include <unistd.h>
#endif

typedef struct TrackingAllocContext {
  size_t activeAllocs;
  size_t activeBytes;
  size_t totalAllocs;
} TrackingAllocContext;

static OPSTATUS TrackAlloc(void *context, size_t size, size_t alignment,
                           void **outPtr) {
  TrackingAllocContext *ctx = (TrackingAllocContext *)context;
  void *ptr;
  (void)alignment;
  if (ctx == NULL || outPtr == NULL) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  ptr = malloc(size > 0U ? size : 1U);
  if (ptr == NULL) {
    return STATUS_CONST(OUT_OF_MEMORY);
  }
  ++ctx->activeAllocs;
  ++ctx->totalAllocs;
  ctx->activeBytes += size;
  *outPtr = ptr;
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS TrackRealloc(void *context, void *ptr, size_t oldSize,
                             size_t newSize, size_t alignment, void **outPtr) {
  TrackingAllocContext *ctx = (TrackingAllocContext *)context;
  void *next;
  (void)alignment;
  if (ctx == NULL || outPtr == NULL) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  next = realloc(ptr, newSize > 0U ? newSize : 1U);
  if (next == NULL) {
    return STATUS_CONST(OUT_OF_MEMORY);
  }
  ctx->activeBytes = ctx->activeBytes - oldSize + newSize;
  *outPtr = next;
  return STATUS_CONST(SUCCESS);
}

static void TrackFree(void *context, void *ptr, size_t size) {
  TrackingAllocContext *ctx = (TrackingAllocContext *)context;
  if (ctx == NULL || ptr == NULL) {
    return;
  }
  assert(ctx->activeAllocs > 0U);
  assert(ctx->activeBytes >= size);
  --ctx->activeAllocs;
  ctx->activeBytes -= size;
  free(ptr);
}

static MODULE_TYPE(Memory, Allocator_Ops) kTrackOps = {
    TrackAlloc, TrackRealloc, TrackFree,
    (uint32_t)MODULE_CONST(Memory, SUPPORTS_REALLOC) |
        (uint32_t)MODULE_CONST(Memory, SUPPORTS_FREE)};

static MODULE_TYPE(Memory, Allocator) MakeTrackingAllocator(
    TrackingAllocContext *ctx) {
  MODULE_TYPE(Memory, Allocator) alloc;
  alloc.context = ctx;
  alloc.ops = &kTrackOps;
  return alloc;
}

typedef struct UserRecord {
  uint64_t id;
  char name[64];
  char email[128];
  uint32_t age;
  bool active;
} UserRecord;

enum {
  USER_FIELD_ID = 0,
  USER_FIELD_NAME = 1,
  USER_FIELD_EMAIL = 2,
  USER_FIELD_AGE = 3,
  USER_FIELD_ACTIVE = 4
};

TEMPLATE_Database_MagnetarTable(User, UserRecord, uint64_t);
TEMPLATE_Database_MagnetarQuery(User, UserRecord);

static const MODULE_TYPE(Database, MagnetarFieldDesc) kUserFields[] = {
    {"id", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, U64),
     (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, KEY) |
         (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, AUTO_ID),
     (uint32_t)offsetof(UserRecord, id), (uint32_t)sizeof(uint64_t)},
    {"name", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, FIXED_TEXT),
     (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, INDEX),
     (uint32_t)offsetof(UserRecord, name), 64U},
    {"email", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, FIXED_TEXT),
     (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, UNIQUE),
     (uint32_t)offsetof(UserRecord, email), 128U},
    {"age", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, U32),
     (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, INDEX),
     (uint32_t)offsetof(UserRecord, age), (uint32_t)sizeof(uint32_t)},
    {"active", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, BOOL),
     (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
     (uint32_t)offsetof(UserRecord, active), (uint32_t)sizeof(bool)},
};

static const MODULE_TYPE(Database, MagnetarSchemaDesc) kUserSchema = {
    "Users", 1U, (uint32_t)sizeof(UserRecord), kUserFields, 5U};

static char gTestRoot[512];
static char kTestDbPath[512];

static void InitTestPaths(void) {
  char tmpDir[384];
  char leaf[96];
  size_t req = 0U;
  unsigned long pid = 0UL;
  assert(MODULE_CALL(File, Path, TempDir, (tmpDir, sizeof(tmpDir), &req)) ==
         STATUS_CONST(SUCCESS));
#if OS_WINDOWS
  pid = (unsigned long)GetCurrentProcessId();
#elif !OS_WASI
  pid = (unsigned long)getpid();
#endif
  snprintf(leaf, sizeof(leaf), "cosmeron_magnetar_query_%lu", pid);
  assert(MODULE_CALL(File, Path, Join,
                     (tmpDir, leaf, gTestRoot, sizeof(gTestRoot), &req)) ==
         STATUS_CONST(SUCCESS));
  (void)MODULE_CALL(File, Directory, RemoveAll, (gTestRoot));
  assert(MODULE_CALL(File, Directory, CreateAll, (gTestRoot)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Path, Join,
                     (gTestRoot, "query_test.mgtr", kTestDbPath,
                      sizeof(kTestDbPath), &req)) == STATUS_CONST(SUCCESS));
}

static void CleanupTestRoot(void) {
  (void)MODULE_CALL(File, Directory, RemoveAll, (gTestRoot));
}

static void CleanupTestFile(void) { (void)remove(kTestDbPath); }

static bool IsActivePredicate(const void *record, void *context) {
  const UserRecord *u = (const UserRecord *)record;
  (void)context;
  return u->active;
}

typedef struct ForEachState {
  size_t visited;
  size_t stopAfter;
} ForEachState;

static OPSTATUS StopEarlyVisitor(const void *record, void *context,
                                 bool *outContinue) {
  ForEachState *st = (ForEachState *)context;
  (void)record;
  ++st->visited;
  *outContinue = (st->visited < st->stopAfter);
  return STATUS_CONST(SUCCESS);
}

static void SeedUsers(MODULE_TYPED(Database, MagnetarTable, User) *users,
                      MODULE_TYPE(Database, MagnetarTransaction) *tx) {
  const char *names[20] = {
      "Alice",   "Alan",   "Alicia", "Bob",    "Brian",  "Carol",  "Clara",
      "Dave",    "Diana",  "Eve",    "Frank",  "Grace",  "Heidi",  "Ivan",
      "Judy",    "Mallory","Niaj",   "Olivia", "Peggy",  "Sybil"};
  const uint32_t ages[20] = {
      29U, 22U, 34U, 35U, 19U, 29U, 40U, 31U, 26U, 24U,
      28U, 33U, 21U, 45U, 27U, 38U, 23U, 30U, 25U, 50U};

  for (size_t i = 0U; i < 20U; ++i) {
    UserRecord u = {0};
    snprintf(u.name, sizeof(u.name), "%s", names[i]);
    snprintf(u.email, sizeof(u.email), "%s%zu@cosmeron.dev", names[i], i);
    u.age = ages[i];
    u.active = (i % 2U == 0U);
    assert(MODULE_FUNC(Database, MagnetarTable, User, Insert)(users, tx, &u) ==
           STATUS_CONST(SUCCESS));
  }
}

static void TestFluentQueries(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarEngine, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarEngine) engine = {0};
  MODULE_TYPE(Database, MagnetarTransaction) tx = {0};
  MODULE_TYPED(Database, MagnetarTable, User) users = {0};
  MODULE_TYPED(Database, MagnetarQuery, User) q = {0};
  UserRecord results[20];
  UserRecord single = {0};
  size_t count = 0U;
  uint64_t uCount = 0U;
  bool exists = false;

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);

  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&engine, kTestDbPath,
                                                     &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_WRITE)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, User, Attach)(&users, &tx,
                                                            &kUserSchema) ==
         STATUS_CONST(SUCCESS));
  SeedUsers(&users, &tx);
  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));

  /* Read-only queries */
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_ONLY)) ==
         STATUS_CONST(SUCCESS));

  /* 1. FilterEq on UNIQUE (email) */
  {
    char targetEmail[128] = "Grace11@cosmeron.dev";
    MODULE_FUNC(Database, MagnetarQuery, User, Prepare)(&q, &users.base, &tx);
    assert(MODULE_FUNC(Database, MagnetarQuery, User, First)(
               MODULE_FUNC(Database, MagnetarQuery, User, FilterEq)(
                   &q, USER_FIELD_EMAIL, targetEmail),
               &single) == STATUS_CONST(SUCCESS));
    assert(strcmp(single.name, "Grace") == 0 && single.age == 33U);
  }

  /* 2. FilterEq on non-unique INDEX (age == 29) -> Alice and Carol */
  {
    uint32_t age29 = 29U;
    MODULE_FUNC(Database, MagnetarQuery, User, Prepare)(&q, &users.base, &tx);
    assert(MODULE_FUNC(Database, MagnetarQuery, User, Collect)(
               MODULE_FUNC(Database, MagnetarQuery, User, FilterEq)(
                   &q, USER_FIELD_AGE, &age29),
               results, 20U, &count) == STATUS_CONST(SUCCESS));
    assert(count == 2U);
    assert(strcmp(results[0].name, "Alice") == 0);
    assert(strcmp(results[1].name, "Carol") == 0);
  }

  /* 3. FilterRange(age in [25, 35]) + SortBy(name, ASC) + Skip(2) + Limit(3) */
  {
    uint32_t minAge = 25U;
    uint32_t maxAge = 35U;
    MODULE_FUNC(Database, MagnetarQuery, User, Prepare)(&q, &users.base, &tx);
    assert(MODULE_FUNC(Database, MagnetarQuery, User, Collect)(
               MODULE_FUNC(Database, MagnetarQuery, User, Limit)(
                   MODULE_FUNC(Database, MagnetarQuery, User, Skip)(
                       MODULE_FUNC(Database, MagnetarQuery, User, SortBy)(
                           MODULE_FUNC(Database, MagnetarQuery, User,
                                       FilterRange)(&q, USER_FIELD_AGE, &minAge,
                                                    &maxAge),
                           USER_FIELD_NAME,
                           MODULE_CONST(Database, MagnetarSortOrder, ASC)),
                       2U),
                   3U),
               results, 20U, &count) == STATUS_CONST(SUCCESS));
    assert(count == 3U);
    assert(strcmp(results[0].name, "Bob") == 0);
    assert(strcmp(results[1].name, "Carol") == 0);
    assert(strcmp(results[2].name, "Dave") == 0);
  }

  /* 4. FilterPrefix(name starts with "Al") -> Alan, Alice, Alicia */
  {
    MODULE_FUNC(Database, MagnetarQuery, User, Prepare)(&q, &users.base, &tx);
    assert(MODULE_FUNC(Database, MagnetarQuery, User, Collect)(
               MODULE_FUNC(Database, MagnetarQuery, User, FilterPrefix)(
                   &q, USER_FIELD_NAME, "Al"),
               results, 20U, &count) == STATUS_CONST(SUCCESS));
    assert(count == 3U);
    assert(strcmp(results[0].name, "Alan") == 0);
    assert(strcmp(results[1].name, "Alice") == 0);
    assert(strcmp(results[2].name, "Alicia") == 0);
  }

  /* 5. FilterGt + FilterNeq + FilterBy(active) + ForEach early stop */
  {
    uint32_t minAge = 25U;
    uint32_t exclAge = 29U;
    ForEachState st = {0U, 2U};
    MODULE_FUNC(Database, MagnetarQuery, User, Prepare)(&q, &users.base, &tx);
    assert(MODULE_FUNC(Database, MagnetarQuery, User, ForEach)(
               MODULE_FUNC(Database, MagnetarQuery, User, FilterBy)(
                   MODULE_FUNC(Database, MagnetarQuery, User, FilterNeq)(
                       MODULE_FUNC(Database, MagnetarQuery, User, FilterGt)(
                           &q, USER_FIELD_AGE, &minAge),
                       USER_FIELD_AGE, &exclAge),
                   IsActivePredicate, NULL),
               StopEarlyVisitor, &st) == STATUS_CONST(SUCCESS));
    assert(st.visited == 2U);
  }

  /* 6. SortBy(age, DESC) + Count + Exists */
  {
    MODULE_FUNC(Database, MagnetarQuery, User, Prepare)(&q, &users.base, &tx);
    assert(MODULE_FUNC(Database, MagnetarQuery, User, First)(
               MODULE_FUNC(Database, MagnetarQuery, User, SortBy)(
                   &q, USER_FIELD_AGE,
                   MODULE_CONST(Database, MagnetarSortOrder, DESC)),
               &single) == STATUS_CONST(SUCCESS));
    assert(strcmp(single.name, "Sybil") == 0 && single.age == 50U);

    assert(MODULE_FUNC(Database, MagnetarQuery, User, Count)(&q, &uCount) ==
           STATUS_CONST(SUCCESS));
    assert(uCount == 20U);

    assert(MODULE_FUNC(Database, MagnetarQuery, User, Exists)(&q, &exists) ==
           STATUS_CONST(SUCCESS));
    assert(exists);
  }

  /* 7. Sticky OPSTATUS error propagation */
  {
    uint32_t age = 30U;
    MODULE_FUNC(Database, MagnetarQuery, User, Prepare)(&q, &users.base, &tx);
    assert(MODULE_FUNC(Database, MagnetarQuery, User, Collect)(
               MODULE_FUNC(Database, MagnetarQuery, User, Limit)(
                   MODULE_FUNC(Database, MagnetarQuery, User, FilterEq)(
                       &q, 99U, &age),
                   5U),
               results, 20U, &count) == STATUS_CONST(INVALID_ARGUMENT));
    assert(count == 0U);
  }

  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));

  /* 8. RemoveMatching (age < 25 -> Alan 22, Brian 19, Eve 24, Heidi 21, Niaj 23 = 5 users) */
  {
    uint32_t age25 = 25U;
    uint64_t removed = 0U;
    assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
               &tx, &engine,
               MODULE_CONST(Database, MagnetarTxMode, READ_WRITE)) ==
           STATUS_CONST(SUCCESS));
    MODULE_FUNC(Database, MagnetarQuery, User, Prepare)(&q, &users.base, &tx);
    assert(MODULE_FUNC(Database, MagnetarQuery, User, RemoveMatching)(
               MODULE_FUNC(Database, MagnetarQuery, User, FilterLt)(
                   &q, USER_FIELD_AGE, &age25),
               &removed) == STATUS_CONST(SUCCESS));
    assert(removed == 5U);
    assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
           STATUS_CONST(SUCCESS));
  }

  /* Reopen and verify remaining 15 users + index consistency */
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&engine) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&engine, kTestDbPath,
                                                     &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_ONLY)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, User, Attach)(&users, &tx,
                                                            &kUserSchema) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, User, Count)(&users, &tx,
                                                           &uCount) ==
         STATUS_CONST(SUCCESS));
  assert(uCount == 15U);

  {
    char deletedEmail[128] = "Alan1@cosmeron.dev";
    assert(MODULE_FUNC(Database, MagnetarTable, User, GetByUnique)(
               &users, &tx, USER_FIELD_EMAIL, deletedEmail, &single) ==
           STATUS_CONST(NOT_FOUND));
  }

  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&engine) ==
         STATUS_CONST(SUCCESS));

  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);
  CleanupTestFile();
}

int main(void) {
  InitTestPaths();
  TestFluentQueries();
  CleanupTestRoot();
  printf("MagnetarQuery tests passed!\n");
  return 0;
}
