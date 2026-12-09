#include "../../Cosmeron/Modules/Random/Random.h"

#include <stdio.h>

int main(void) {
  MODULE_TYPE(Random, XoshiroState) state;
  MODULE_TYPE(Random, Source) source = {0};
  int32_t deck[] = {1, 2, 3, 4, 5, 6};
  size_t i;

  if (MODULE_CALL(Random, Source, InitWithState,
                  (&source, MODULE_CALL(Random, Xoshiro, Descriptor, ()),
                   &state, sizeof(state), UINT64_C(2026),
                   CALLABLE_EMPTY)) != STATUS_CONST(SUCCESS)) {
    return 1;
  }

  if (MODULE_CALL(Random, Shuffle, ArrayFromSource,
                  (deck, 6U, sizeof(int32_t), &source)) !=
      STATUS_CONST(SUCCESS)) {
    MODULE_CALL(Random, Source, Destroy, (&source));
    return 1;
  }

  for (i = 0U; i < 6U; ++i) {
    printf("%d%s", deck[i], (i + 1U < 6U) ? " " : "\n");
  }

  MODULE_CALL(Random, Source, Destroy, (&source));
  return 0;
}
