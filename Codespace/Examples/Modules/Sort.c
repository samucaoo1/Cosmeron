#include "../../Cosmeron/Modules/Sort/Sort.h"

#include <stdio.h>

static CMPOUT CompareNumbers(const void *left, const void *right,
                             void *context) {
  int32_t a = *(const int32_t *)left;
  int32_t b = *(const int32_t *)right;
  (void)context;
  if (a < b) {
    return COMPARISON_CONST(LOWER);
  }
  if (a > b) {
    return COMPARISON_CONST(HIGHER);
  }
  return COMPARISON_CONST(EQUAL);
}

int main(void) {
  int32_t values[] = {42, -7, 13, 0, 99, 4};
  size_t count = sizeof(values) / sizeof(values[0]);
  TDELEGATE(Comparison) cmp =
      DELEGATE_FUNC(Comparison_Bind)(CompareNumbers, NULL);
  size_t i;

  if (MODULE_CALL(Sort, Array, Sort, (values, count, sizeof(int32_t), cmp)) !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }

  for (i = 0U; i < count; ++i) {
    printf("%d%s", values[i], (i + 1U < count) ? " " : "\n");
  }

  return 0;
}
