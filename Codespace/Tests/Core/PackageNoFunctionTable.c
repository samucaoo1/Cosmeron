#define PACKAGE_DISABLE_FUNCTION_TABLE
#include "../../Cosmeron/Core/Module/Package.h"
#include <assert.h>

COSMERON_PACKAGE_DEF(Calc,
    FUNCTION(int, DoubleVal, (int x)),
    FUNCTION_INLINE(int, TripleVal, (int x), {
        return x * 3;
    }),
    FUNCTION(int, ConstZero, ())
);

PACKAGE_FUNCTION_IMPLEMENT_EX(Calc, int, DoubleVal, (int x)) {
  return x * 2;
}

PACKAGE_FUNCTION_IMPLEMENT_EX(Calc, int, ConstZero, ()) {
  return 0;
}

PACKAGE_IMPLEMENT(Calc);

int main(void) {
  assert(Calc_DoubleVal(21) == 42);
  assert(Calc_TripleVal(10) == 30);
  assert(Calc_ConstZero() == 0);
  return 0;
}
