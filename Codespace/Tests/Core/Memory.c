#include "../../Cosmeron/Core/Memory/Alloc.h"
#include "../../Cosmeron/Core/Algorithm/Swap.h"

#include <stdint.h>

int main(void) {
  int *values = NULL;
  int *original;
  int sentinelValue = 7;
  void *bytes = NULL;
  void *sentinel = &sentinelValue;
  OPSTATUS status;

  status = MODULE_FUNC(Memory, Alloc, Bytes)(&bytes, 16);
  if (status != STATUS_CONST(SUCCESS) || !bytes)
    return 1;

  status = MODULE_FUNC(Memory, Alloc, ReallocBytes)(&bytes, 32);
  if (status != STATUS_CONST(SUCCESS) || !bytes)
    return 16;

  status = MODULE_FUNC(Memory, Alloc, Free)(&bytes);
  if (status != STATUS_CONST(SUCCESS) || bytes != NULL)
    return 2;

  status = MODULE_FUNC(Memory, Alloc, Free)(NULL);
  if (status != STATUS_CONST(INVALID_ARGUMENT))
    return 3;

  bytes = sentinel;
  status = MODULE_FUNC(Memory, Alloc, Array)(&bytes, SIZE_MAX, sizeof(int));
  if (status != STATUS_CONST(ARITHMETIC_OVERFLOW) || bytes != sentinel)
    return 4;

  status = MODULE_FUNC(Memory, Alloc, Array)(&values, 4, sizeof(int));
  if (status != STATUS_CONST(SUCCESS) || !values)
    return 5;

  values[0] = 7;

  status = MODULE_FUNC(Memory, Alloc, ReallocArray)(&values, 8U, sizeof(int));
  if (status != STATUS_CONST(SUCCESS) || values == NULL)
    return 17;
  if (values[0] != 7)
    return 18;
  original = values;

  status = MODULE_FUNC(Memory, Alloc, ReallocArray)(&values, SIZE_MAX, sizeof(int));
  if (status != STATUS_CONST(ARITHMETIC_OVERFLOW) || values != original ||
      values[0] != 7)
    return 7;

  status = MODULE_FUNC(Memory, Alloc, Free)(&values);
  if (status != STATUS_CONST(SUCCESS) || values != NULL)
    return 8;

  {
    int left[] = {1, 2};
    int right[] = {3, 4};
    size_t i = 0;
    size_t j = 0;
    if (MODULE_FUNC(Algorithm, Swap, Bytes)(&left[i++], &right[j++],
                                            sizeof(int)) !=
        STATUS_CONST(SUCCESS))
      return 9;
    if (i != 1 || j != 1 || left[0] != 3 || right[0] != 1)
      return 10;
  }

  return 0;
}
