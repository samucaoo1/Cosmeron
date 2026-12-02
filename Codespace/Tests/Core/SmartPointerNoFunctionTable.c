#define POINTER_DISABLE_FUNCTION_TABLE

#include "../../Cosmeron/Core/Memory/Pointer/Pointer.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

TEMPLATE_Pointer_Unique(int, int);
TEMPLATE_Pointer_Weak(int, int);
TEMPLATE_Pointer_Shared(int, int);
TEMPLATE_Pointer_AtomicWeak(int, int);
TEMPLATE_Pointer_AtomicShared(int, int);

struct NoFtIntrusiveNode {
  MODULE_TYPE(Pointer, IntrusiveHeader) refHeader;
  int value;
};
TEMPLATE_Pointer_Intrusive(NoFtNode, struct NoFtIntrusiveNode);

int main(void) {
  /* Unique */
  MODULE_TYPED(Pointer, Unique, int) u = {0};
  assert(MODULE_FUNC(Pointer, Unique, int, Alloc)(&u, 10) ==
         STATUS_CONST(SUCCESS));
  assert(*MODULE_FUNC(Pointer, Unique, int, Get)(&u) == 10);
  MODULE_FUNC(Pointer, Unique, int, Free)(&u);

  /* Shared + Weak */
  MODULE_TYPED(Pointer, Shared, int) s = {0};
  MODULE_TYPED(Pointer, Weak, int) w = {0};
  assert(MODULE_FUNC(Pointer, Shared, int, Alloc)(&s, 20) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Pointer, Shared, int, Downgrade)(&s, &w) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Pointer, Weak, int, UseCount)(&w) == 1U);
  MODULE_FUNC(Pointer, Shared, int, Free)(&s);
  assert(MODULE_FUNC(Pointer, Weak, int, IsExpired)(&w));
  MODULE_FUNC(Pointer, Weak, int, Free)(&w);

  /* AtomicShared + AtomicWeak */
  MODULE_TYPED(Pointer, AtomicShared, int) as = {0};
  MODULE_TYPED(Pointer, AtomicWeak, int) aw = {0};
  assert(MODULE_FUNC(Pointer, AtomicShared, int, Alloc)(&as, 30) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Pointer, AtomicShared, int, Downgrade)(&as, &aw) ==
         STATUS_CONST(SUCCESS));
  MODULE_TYPED(Pointer, AtomicShared, int) as2 = {0};
  assert(MODULE_FUNC(Pointer, AtomicWeak, int, Upgrade)(&aw, &as2) ==
         STATUS_CONST(SUCCESS));
  assert(*MODULE_FUNC(Pointer, AtomicShared, int, Get)(&as2) == 30);
  MODULE_FUNC(Pointer, AtomicShared, int, Free)(&as);
  MODULE_FUNC(Pointer, AtomicShared, int, Free)(&as2);
  assert(MODULE_FUNC(Pointer, AtomicWeak, int, IsExpired)(&aw));
  MODULE_FUNC(Pointer, AtomicWeak, int, Free)(&aw);

  /* Intrusive */
  void *raw = NULL;
  assert(MODULE_FUNC(Memory, Alloc, Bytes)(
             &raw, sizeof(struct NoFtIntrusiveNode)) == STATUS_CONST(SUCCESS));
  struct NoFtIntrusiveNode *node = (struct NoFtIntrusiveNode *)raw;
  node->refHeader.refCount = 0U;
  node->value = 40;
  MODULE_TYPED(Pointer, Intrusive, NoFtNode) ip = {0};
  assert(MODULE_FUNC(Pointer, Intrusive, NoFtNode, FromPointer)(&ip, node) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Pointer, Intrusive, NoFtNode, Get)(&ip)->value == 40);
  MODULE_FUNC(Pointer, Intrusive, NoFtNode, Free)(&ip);

  printf("SmartPointerNoFunctionTable tests passed!\n");
  return 0;
}
