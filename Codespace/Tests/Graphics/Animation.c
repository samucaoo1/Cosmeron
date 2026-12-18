#include "../../Cosmeron/Modules/Graphics/Graphics.h"

#include <assert.h>
#include <stdio.h>

static bool NearF(float a, float b, float eps) {
  float d = a - b;
  if (d < 0.0f) {
    d = -d;
  }
  return d <= eps;
}

static void TestAllEasings(void) {
  for (int k = 0; k <= 15; ++k) {
    MODULE_ENUM(Graphics, EasingKind) kind =
        (MODULE_ENUM(Graphics, EasingKind))k;
    float v0 = MODULE_CALL(Graphics, Easing, Evaluate, (0.0f, kind));
    float v1 = MODULE_CALL(Graphics, Easing, Evaluate, (1.0f, kind));
    float vMid = MODULE_CALL(Graphics, Easing, Evaluate, (0.5f, kind));
    assert(NearF(v0, 0.0f, 1e-4f));
    assert(NearF(v1, 1.0f, 1e-4f));
    assert(vMid >= -1.0f && vMid <= 2.0f);
  }
  assert(NearF(MODULE_CALL(Graphics, Easing, Evaluate,
                           (0.5f, MODULE_CONST(Graphics, EasingKind, LINEAR))),
               0.5f, 1e-5f));
  assert(NearF(MODULE_CALL(Graphics, Easing, Evaluate,
                           (0.5f, MODULE_CONST(Graphics, EasingKind, IN_QUAD))),
               0.25f, 1e-5f));
}

static void TestAnimationLifecycle(void) {
  MODULE_TYPE(Graphics, Animation) anim = {0};
  assert(MODULE_CALL(Graphics, Animation, Configure,
                     (&anim, 10.0f, 110.0f, 2.0f,
                      MODULE_CONST(Graphics, EasingKind, LINEAR))) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Graphics, Animation, IsFinished, (&anim)));
  assert(NearF(MODULE_CALL(Graphics, Animation, Value, (&anim)), 10.0f, 1e-4f));

  assert(MODULE_CALL(Graphics, Animation, Update, (&anim, 1.0f)) ==
         STATUS_CONST(SUCCESS));
  assert(NearF(MODULE_CALL(Graphics, Animation, Progress, (&anim)), 0.5f, 1e-4f));
  assert(NearF(MODULE_CALL(Graphics, Animation, Value, (&anim)), 60.0f, 1e-3f));

  assert(MODULE_CALL(Graphics, Animation, Update, (&anim, 1.5f)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Animation, IsFinished, (&anim)));
  assert(NearF(MODULE_CALL(Graphics, Animation, Value, (&anim)), 110.0f, 1e-3f));

  /* Loop + Reverse (ping-pong) */
  assert(MODULE_CALL(Graphics, Animation, Reset, (&anim)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Animation, SetLoop, (&anim, true)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Animation, SetReverse, (&anim, true)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Animation, Update, (&anim, 2.0f)) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Graphics, Animation, IsFinished, (&anim)));
  assert(MODULE_CALL(Graphics, Animation, Update, (&anim, 1.0f)) ==
         STATUS_CONST(SUCCESS));
  assert(NearF(MODULE_CALL(Graphics, Animation, Progress, (&anim)), 0.5f, 1e-4f));
}

int main(void) {
  TestAllEasings();
  TestAnimationLifecycle();
  printf("Graphics/Animation tests passed!\n");
  return 0;
}
