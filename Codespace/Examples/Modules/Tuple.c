#include "../../Cosmeron/Modules/Tuple/Tuple.h"

#include <stdio.h>

TEMPLATE_INSTANTIATE(Tuple, Pair, KeyVal, const char *, int32_t);

int main(void) {
  MODULE_TYPED(Tuple, Pair, KeyVal) pair =
      MODULE_FUNC(Tuple, Pair, KeyVal, Pack)("answer", 42);
  MODULE_TYPED(Tuple, Dual, Int32) dual =
      MODULE_FUNC(Tuple, Dual, Int32, Pack)(10, 20);
  MODULE_TYPED(Tuple, Triple, UInt32) triple = {
      .first = 1U, .second = 2U, .third = 3U};
  MODULE_TYPED(Tuple, Quad, Int64) quad = {
      .first = -1, .second = 2, .third = -3, .fourth = 4};
  MODULE_TYPED(Tuple, Penta, Int32) penta =
      MODULE_FUNC(Tuple, Penta, Int32, Pack)(1, 2, 3, 4, 5);

  printf("Pair: (%s, %d)\n", pair.key, (int)pair.value);
  printf("Dual: (%d, %d)\n", (int)dual.col, (int)dual.row);
  printf("Triple: (%u, %u, %u)\n", triple.first, triple.second, triple.third);
  printf("Quad: (%lld, %lld, %lld, %lld)\n", (long long)quad.first,
         (long long)quad.second, (long long)quad.third,
         (long long)quad.fourth);
  printf("Penta: (%d, %d, %d, %d, %d)\n", (int)penta.first, (int)penta.second,
         (int)penta.third, (int)penta.fourth, (int)penta.fifth);

  return 0;
}
