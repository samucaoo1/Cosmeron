#include "../../Cosmeron/Core/Memory/Pointer/Pointer.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

TEMPLATE_Pointer_Unique(int, int);
TEMPLATE_Pointer_Weak(int, int);
TEMPLATE_Pointer_Shared(int, int);
TEMPLATE_Pointer_AtomicWeak(int, int);
TEMPLATE_Pointer_AtomicShared(int, int);

/* Verify alias macros work with trailing semicolon under -Wpedantic -Werror */
TEMPLATE_AtomicWeak(u32, uint32_t);
TEMPLATE_AtomicShared(u32, uint32_t);

struct TestIntrusiveNode {
  MODULE_TYPE(Pointer, IntrusiveHeader) refHeader;
  int value;
};
TEMPLATE_Intrusive(TestNode, struct TestIntrusiveNode);

static void Test_UniquePtr(void) {
  MODULE_TYPED(Pointer, Unique, int) u1 = {0};
  MODULE_FUNC(Pointer, Unique, int, Init)(&u1);
  assert(!OBJECT_CALL_0(&u1, IsValid));

  /* Alloc */
  assert(OBJECT_CALL(&u1, Alloc, 42) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&u1, IsValid));
  assert(OBJECT_CALL_0(&u1, Get) != NULL);
  assert(*OBJECT_CALL_0(&u1, Get) == 42);

  /* GetMutable */
  int *mut = OBJECT_CALL_0(&u1, GetMutable);
  assert(mut != NULL);
  *mut = 84;
  assert(*OBJECT_CALL_0(&u1, Get) == 84);

  /* Self-reset must not free the pointer */
  assert(OBJECT_CALL(&u1, Reset, mut) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&u1, IsValid));
  assert(*OBJECT_CALL_0(&u1, Get) == 84);

  /* AllocZero (replaces existing value without leak) */
  assert(OBJECT_CALL_0(&u1, AllocZero) == STATUS_CONST(SUCCESS));
  assert(*OBJECT_CALL_0(&u1, Get) == 0);

  /* Move onto uninitialized {0} struct */
  MODULE_TYPED(Pointer, Unique, int) u2 = {0};
  assert(MODULE_FUNC(Pointer, Unique, int, Move)(&u2, &u1) ==
         STATUS_CONST(SUCCESS));
  assert(!OBJECT_CALL_0(&u1, IsValid));
  assert(OBJECT_CALL_0(&u2, IsValid));
  assert(*OBJECT_CALL_0(&u2, Get) == 0);

  /* Swap */
  assert(OBJECT_CALL(&u1, Alloc, 11) == STATUS_CONST(SUCCESS));
  OBJECT_CALL(&u1, Swap, &u2);
  assert(*OBJECT_CALL_0(&u1, Get) == 0);
  assert(*OBJECT_CALL_0(&u2, Get) == 11);

  /* Release */
  int *released = NULL;
  assert(OBJECT_CALL(&u2, Release, &released) == STATUS_CONST(SUCCESS));
  assert(released != NULL && *released == 11);
  assert(!OBJECT_CALL_0(&u2, IsValid));
  void *rawReleased = (void *)released;
  MODULE_FUNC(Memory, Alloc, Free)(&rawReleased);

  /* Free */
  OBJECT_CALL_0(&u1, Free);
  assert(!OBJECT_CALL_0(&u1, IsValid));

  /* FromPointer overwrite without leak */
  void *rawA = NULL;
  void *rawB = NULL;
  assert(MODULE_FUNC(Memory, Alloc, Bytes)(&rawA, sizeof(int)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Alloc, Bytes)(&rawB, sizeof(int)) ==
         STATUS_CONST(SUCCESS));
  *(int *)rawA = 123;
  *(int *)rawB = 456;
  assert(OBJECT_CALL(&u1, FromPointer, (int *)rawA) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&u1, FromPointer, (int *)rawB) == STATUS_CONST(SUCCESS));
  assert(*OBJECT_CALL_0(&u1, Get) == 456);

  OBJECT_CALL_0(&u1, Free);
}

static void Test_SharedPtrAndWeakPtr(void) {
  MODULE_TYPED(Pointer, Shared, int) s1 = {0};
  MODULE_FUNC(Pointer, Shared, int, Init)(&s1);

  /* FromPointer(NULL) must not allocate a control block */
  assert(OBJECT_CALL(&s1, FromPointer, NULL) == STATUS_CONST(SUCCESS));
  assert(!OBJECT_CALL_0(&s1, IsValid));
  assert(OBJECT_CALL_0(&s1, UseCount) == 0U);

  /* Alloc */
  assert(OBJECT_CALL(&s1, Alloc, 100) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&s1, IsValid));
  assert(OBJECT_CALL_0(&s1, UseCount) == 1U);
  assert(OBJECT_CALL_0(&s1, Unique));
  assert(*OBJECT_CALL_0(&s1, Get) == 100);

  /* Self-reset with ResetWithPointer */
  int *s1Mut = OBJECT_CALL_0(&s1, GetMutable);
  assert(OBJECT_CALL(&s1, ResetWithPointer, s1Mut) == STATUS_CONST(SUCCESS));
  assert(*OBJECT_CALL_0(&s1, Get) == 100);

  /* Clone & self-clone */
  MODULE_TYPED(Pointer, Shared, int) s2 = {0};
  assert(OBJECT_CALL(&s1, Clone, &s2) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&s2, Clone, &s2) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&s1, UseCount) == 2U);
  assert(!OBJECT_CALL_0(&s1, Unique));
  assert(*OBJECT_CALL_0(&s2, Get) == 100);

  /* Overwrite s2 via Alloc without leak */
  assert(OBJECT_CALL(&s2, Alloc, 200) == STATUS_CONST(SUCCESS));
  assert(*OBJECT_CALL_0(&s2, Get) == 200);
  assert(OBJECT_CALL_0(&s1, UseCount) == 1U);
  assert(OBJECT_CALL_0(&s2, UseCount) == 1U);

  /* Swap */
  OBJECT_CALL(&s1, Swap, &s2);
  assert(*OBJECT_CALL_0(&s1, Get) == 200);
  assert(*OBJECT_CALL_0(&s2, Get) == 100);

  /* Move onto {0} */
  MODULE_TYPED(Pointer, Shared, int) sMoved = {0};
  assert(MODULE_FUNC(Pointer, Shared, int, Move)(&sMoved, &s2) ==
         STATUS_CONST(SUCCESS));
  assert(!OBJECT_CALL_0(&s2, IsValid));
  assert(*OBJECT_CALL_0(&sMoved, Get) == 100);

  /* WeakPtr Downgrade, Clone, Move, Swap, Upgrade */
  MODULE_TYPED(Pointer, Weak, int) w1 = {0};
  assert(OBJECT_CALL(&sMoved, Downgrade, &w1) == STATUS_CONST(SUCCESS));
  assert(!OBJECT_CALL_0(&w1, IsExpired));
  assert(OBJECT_CALL_0(&w1, IsValid));
  assert(OBJECT_CALL_0(&w1, UseCount) == 1U);

  MODULE_TYPED(Pointer, Weak, int) w2 = {0};
  assert(OBJECT_CALL(&w1, Clone, &w2) == STATUS_CONST(SUCCESS));
  MODULE_TYPED(Pointer, Weak, int) w3 = {0};
  assert(MODULE_FUNC(Pointer, Weak, int, Move)(&w3, &w2) ==
         STATUS_CONST(SUCCESS));
  OBJECT_CALL(&w1, Swap, &w3);
  assert(OBJECT_CALL_0(&w1, UseCount) == 1U);

  /* Release weak before strong */
  OBJECT_CALL_0(&w3, Free);
  assert(OBJECT_CALL_0(&w3, IsExpired));

  /* Upgrade while alive */
  MODULE_TYPED(Pointer, Shared, int) s3 = {0};
  assert(OBJECT_CALL(&w1, Upgrade, &s3) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&s3, UseCount) == 2U);

  /* Release all strong before weak */
  OBJECT_CALL_0(&sMoved, Free);
  OBJECT_CALL_0(&s3, Free);
  assert(OBJECT_CALL_0(&w1, IsExpired));
  assert(OBJECT_CALL(&w1, Upgrade, &s3) == STATUS_CONST(NOT_FOUND));
  OBJECT_CALL_0(&w1, Free);

  /* ResetWithPointer(NULL) */
  assert(OBJECT_CALL(&s1, ResetWithPointer, NULL) == STATUS_CONST(SUCCESS));
  assert(!OBJECT_CALL_0(&s1, IsValid));
}

static void Test_AtomicSharedAndWeakPtr(void) {
  MODULE_TYPED(Pointer, AtomicShared, int) sa1 = {0};
  MODULE_FUNC(Pointer, AtomicShared, int, Init)(&sa1);

  assert(OBJECT_CALL(&sa1, FromPointer, NULL) == STATUS_CONST(SUCCESS));
  assert(!OBJECT_CALL_0(&sa1, IsValid));
  assert(OBJECT_CALL_0(&sa1, UseCount) == 0U);

  assert(OBJECT_CALL(&sa1, Alloc, 999) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&sa1, IsValid));
  assert(OBJECT_CALL_0(&sa1, UseCount) == 1U);
  assert(OBJECT_CALL_0(&sa1, Unique));
  assert(*OBJECT_CALL_0(&sa1, Get) == 999);

  /* Self-reset */
  int *sa1Mut = OBJECT_CALL_0(&sa1, GetMutable);
  assert(OBJECT_CALL(&sa1, ResetWithPointer, sa1Mut) == STATUS_CONST(SUCCESS));
  assert(*OBJECT_CALL_0(&sa1, Get) == 999);

  MODULE_TYPED(Pointer, AtomicShared, int) sa2 = {0};
  assert(OBJECT_CALL(&sa1, Clone, &sa2) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&sa1, UseCount) == 2U);

  /* Overwrite sa2 without leak */
  assert(OBJECT_CALL_0(&sa2, AllocZero) == STATUS_CONST(SUCCESS));
  assert(*OBJECT_CALL_0(&sa2, Get) == 0);
  assert(OBJECT_CALL_0(&sa1, UseCount) == 1U);

  /* Downgrade to AtomicWeak */
  MODULE_TYPED(Pointer, AtomicWeak, int) aw1 = {0};
  assert(OBJECT_CALL(&sa1, Downgrade, &aw1) == STATUS_CONST(SUCCESS));
  assert(!OBJECT_CALL_0(&aw1, IsExpired));
  assert(OBJECT_CALL_0(&aw1, IsValid));
  assert(OBJECT_CALL_0(&aw1, UseCount) == 1U);

  MODULE_TYPED(Pointer, AtomicWeak, int) aw2 = {0};
  assert(OBJECT_CALL(&aw1, Clone, &aw2) == STATUS_CONST(SUCCESS));
  MODULE_TYPED(Pointer, AtomicWeak, int) aw3 = {0};
  assert(MODULE_FUNC(Pointer, AtomicWeak, int, Move)(&aw3, &aw2) ==
         STATUS_CONST(SUCCESS));
  OBJECT_CALL(&aw1, Swap, &aw3);

  /* Weak released before strong */
  OBJECT_CALL_0(&aw3, Free);
  assert(OBJECT_CALL_0(&aw3, IsExpired));

  /* Upgrade valid */
  MODULE_TYPED(Pointer, AtomicShared, int) sa3 = {0};
  assert(OBJECT_CALL(&aw1, Upgrade, &sa3) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&sa3, UseCount) == 2U);
  assert(*OBJECT_CALL_0(&sa3, Get) == 999);

  /* Swap & Move */
  OBJECT_CALL(&sa1, Swap, &sa2);
  assert(*OBJECT_CALL_0(&sa1, Get) == 0);
  assert(*OBJECT_CALL_0(&sa2, Get) == 999);

  MODULE_TYPED(Pointer, AtomicShared, int) saMoved = {0};
  assert(MODULE_FUNC(Pointer, AtomicShared, int, Move)(&saMoved, &sa1) ==
         STATUS_CONST(SUCCESS));
  OBJECT_CALL_0(&saMoved, Free);

  /* Strong released before weak */
  OBJECT_CALL_0(&sa2, Free);
  OBJECT_CALL_0(&sa3, Free);
  assert(OBJECT_CALL_0(&aw1, IsExpired));
  assert(!OBJECT_CALL_0(&aw1, IsValid));
  assert(OBJECT_CALL_0(&aw1, UseCount) == 0U);
  assert(OBJECT_CALL(&aw1, Upgrade, &sa3) == STATUS_CONST(NOT_FOUND));
  OBJECT_CALL_0(&aw1, Free);
}

static void Test_IntrusivePtr(void) {
  void *raw = NULL;
  assert(MODULE_FUNC(Memory, Alloc, Bytes)(
             &raw, sizeof(struct TestIntrusiveNode)) == STATUS_CONST(SUCCESS));
  struct TestIntrusiveNode *node = (struct TestIntrusiveNode *)raw;
  node->refHeader.refCount = 0;
  node->value = 555;

  MODULE_TYPED(Pointer, Intrusive, TestNode) ip1 = {0};
  MODULE_FUNC(Pointer, Intrusive, TestNode, Init)(&ip1);
  assert(OBJECT_CALL(&ip1, FromPointer, node) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&ip1, UseCount) == 1U);
  assert(OBJECT_CALL_0(&ip1, Unique));

  /* Self-reset must not free node */
  assert(OBJECT_CALL(&ip1, Reset, node) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&ip1, UseCount) == 1U);
  assert(OBJECT_CALL_0(&ip1, Get)->value == 555);

  /* FromExistingPointer */
  MODULE_TYPED(Pointer, Intrusive, TestNode) ipExisting = {0};
  assert(MODULE_FUNC(Pointer, Intrusive, TestNode, FromExistingPointer)(
             &ipExisting, node) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&ip1, UseCount) == 2U);

  /* Clone & self-clone */
  MODULE_TYPED(Pointer, Intrusive, TestNode) ip2 = {0};
  assert(OBJECT_CALL(&ip1, Clone, &ip2) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL(&ip2, Clone, &ip2) == STATUS_CONST(SUCCESS));
  assert(OBJECT_CALL_0(&ip1, UseCount) == 3U);

  /* Swap & Move */
  OBJECT_CALL(&ip1, Swap, &ip2);
  MODULE_TYPED(Pointer, Intrusive, TestNode) ipMoved = {0};
  assert(MODULE_FUNC(Pointer, Intrusive, TestNode, Move)(&ipMoved, &ipExisting) ==
         STATUS_CONST(SUCCESS));
  assert(!OBJECT_CALL_0(&ipExisting, IsValid));
  assert(OBJECT_CALL_0(&ipMoved, UseCount) == 3U);

  /* Release */
  struct TestIntrusiveNode *released = NULL;
  assert(OBJECT_CALL(&ipMoved, Release, &released) == STATUS_CONST(SUCCESS));
  assert(released == node);
  assert(!OBJECT_CALL_0(&ipMoved, IsValid));
  /* Reattach via FromExistingPointer without incrementing? Release kept refCount=3,
     so decrement via Reset(NULL) on ip1, ip2, and manually free last ref. */
  OBJECT_CALL_0(&ip1, Free);
  OBJECT_CALL_0(&ip2, Free);
  assert(node->refHeader.refCount == 1U);
  assert(OBJECT_CALL(&ip1, FromExistingPointer, node) == STATUS_CONST(SUCCESS));
  /* refCount became 2; drop one manually and Free ip1 */
  node->refHeader.refCount--;
  OBJECT_CALL_0(&ip1, Free);
}

int main(void) {
  Test_UniquePtr();
  Test_SharedPtrAndWeakPtr();
  Test_AtomicSharedAndWeakPtr();
  Test_IntrusivePtr();
  printf("SmartPointer tests passed!\n");
  return 0;
}
