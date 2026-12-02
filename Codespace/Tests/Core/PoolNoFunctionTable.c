#define MEMORY_POOL_DISABLE_FUNCTION_TABLE
#include "../../Cosmeron/Core/Memory/Pool.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
  MODULE_TYPE(Memory, Pool) pool = {0};
  assert(MODULE_FUNC(Memory, Pool, Create)(&pool, sizeof(uint64_t), 4U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Pool, Capacity)(&pool) == 4U);

  void *p = NULL;
  assert(MODULE_FUNC(Memory, Pool, Alloc)(&pool, &p) == STATUS_CONST(SUCCESS));
  assert(p != NULL);
  assert(MODULE_FUNC(Memory, Pool, Allocated)(&pool) == 1U);
  assert(MODULE_FUNC(Memory, Pool, Contains)(&pool, p));

  assert(MODULE_FUNC(Memory, Pool, Free)(&pool, p) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Pool, Allocated)(&pool) == 0U);
  assert(!MODULE_FUNC(Memory, Pool, Contains)(&pool, p));

  assert(MODULE_FUNC(Memory, Pool, Destroy)(&pool) == STATUS_CONST(SUCCESS));
  printf("PoolNoFunctionTable tests passed!\n");
  return 0;
}
