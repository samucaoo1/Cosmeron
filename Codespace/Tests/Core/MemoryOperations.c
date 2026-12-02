#include "../../Cosmeron/Core/Memory/Operations.h"

#include <string.h>

int main(void) {
  char source[] = "Cosmeron";
  char destination[sizeof(source)] = {0};
  char overlap[] = "abcdef";
  int typedSource[] = {1, 2, 3, 4};
  int typedDestination[4] = {0};

  if (MODULE_FUNC(Memory, Operations, Copy)(destination, source,
                                            sizeof(source)) !=
      STATUS_CONST(SUCCESS))
    return 1;
  if (strcmp(destination, source) != 0)
    return 2;

  if (MODULE_FUNC(Memory, Operations, Move)(overlap + 1, overlap, 5) !=
      STATUS_CONST(SUCCESS))
    return 3;
  if (MODULE_FUNC(Memory, Operations, Set)(destination, 'X',
                                           sizeof(destination)) !=
          STATUS_CONST(SUCCESS) ||
      destination[0] != 'X')
    return 20;
  if (MODULE_FUNC(Memory, Operations, Zero)(destination, sizeof(destination)) !=
      STATUS_CONST(SUCCESS))
    return 4;
  if (destination[0] != 0)
    return 5;

  if (MODULE_FUNC(Memory, Operations, CopyArray)(typedDestination, typedSource,
                                                 4, sizeof(int)) !=
      STATUS_CONST(SUCCESS))
    return 6;
  if (memcmp(typedDestination, typedSource, sizeof(typedSource)) != 0)
    return 7;

  if (MODULE_FUNC(Memory, Operations, MoveArray)(
          typedDestination + 1, typedDestination, 3, sizeof(int)) !=
      STATUS_CONST(SUCCESS))
    return 8;
  if (typedDestination[1] != 1 || typedDestination[2] != 2 ||
      typedDestination[3] != 3)
    return 9;

  if (MODULE_FUNC(Memory, Operations, ZeroArray)(typedDestination, 4,
                                                 sizeof(int)) !=
      STATUS_CONST(SUCCESS))
    return 10;
  if (typedDestination[0] != 0 || typedDestination[1] != 0 ||
      typedDestination[2] != 0 || typedDestination[3] != 0)
    return 11;

  if (MODULE_FUNC(Memory, Operations, CopyArray)(typedDestination, typedSource,
                                                 SIZE_MAX, sizeof(int)) !=
      STATUS_CONST(ARITHMETIC_OVERFLOW))
    return 12;

  if (MODULE_FUNC(Memory, Operations, Copy)(NULL, NULL, 0) !=
      STATUS_CONST(SUCCESS))
    return 13;
  if (MODULE_FUNC(Memory, Operations, Copy)(NULL, source, sizeof(source)) !=
      STATUS_CONST(INVALID_ARGUMENT))
    return 14;
  if (MODULE_FUNC(Memory, Operations, Set)(NULL, 0, 0) !=
      STATUS_CONST(SUCCESS))
    return 15;

  {
    int direct[] = {1, 2, 3, 4};
    if (MODULE_FUNC(Memory, Operations, MoveArray)(direct + 1, direct, 3U,
                                                   sizeof(int)) !=
        STATUS_CONST(SUCCESS))
      return 16;
    if (direct[1] != 1 || direct[2] != 2 || direct[3] != 3)
      return 17;
    if (MODULE_FUNC(Memory, Operations, ZeroArray)(direct, 4U, sizeof(int)) !=
        STATUS_CONST(SUCCESS))
      return 18;
    if (direct[0] != 0 || direct[1] != 0 || direct[2] != 0 || direct[3] != 0)
      return 19;
  }

  /* Test overlap protection in Copy */
  {
    char buf[] = "12345678";
    if (MODULE_FUNC(Memory, Operations, Copy)(buf + 1, buf, 4) !=
        STATUS_CONST(INVALID_ARGUMENT))
      return 21;
    if (MODULE_FUNC(Memory, Operations, Copy)(buf, buf + 1, 4) !=
        STATUS_CONST(INVALID_ARGUMENT))
      return 22;
  }

  /* Test Equals predicate */
  {
    int a[] = {1, 2, 3};
    int b[] = {1, 2, 3};
    int c[] = {1, 2, 4};
    if (!MODULE_FUNC(Memory, Operations, Equals)(a, b, sizeof(a)))
      return 23;
    if (MODULE_FUNC(Memory, Operations, Equals)(a, c, sizeof(a)))
      return 24;
    if (!MODULE_FUNC(Memory, Operations, Equals)(NULL, NULL, 0))
      return 25;
  }

  return 0;
}
