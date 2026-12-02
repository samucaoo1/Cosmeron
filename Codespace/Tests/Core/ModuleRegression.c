#include "Cosmeron/Core/Algorithm/Comparison.h"
#include "Cosmeron/Core/Condition/Status.h"
#include "Cosmeron/Core/Module/Module.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ========================================================================== */
/* 1. void * return type in CALLABLE / DELEGATE (must NOT be treated as void) */
/* ========================================================================== */

COSMERON_CALLABLE_FUNCTION(void *, RegAllocCb, (size_t size));
COSMERON_DELEGATE_FUNCTION(void *, RegAllocDl, (size_t size));

static char g_dummy_buf[64];
static void *RegAllocFn(size_t size) {
  return size <= sizeof(g_dummy_buf) ? (void *)g_dummy_buf : NULL;
}
static void *RegAllocCtxFn(size_t size, void *context) {
  size_t offset = *(size_t *)context;
  return (offset + size <= sizeof(g_dummy_buf)) ? (void *)(g_dummy_buf + offset)
                                                : NULL;
}

/* ========================================================================== */
/* 2. Nullary & Non-Nullary Object Method Adapters (incl. AsDelegate(NULL))   */
/* ========================================================================== */

COSMERON_DELEGATE_FUNCTION(int, RegNullaryIntDl, ());
COSMERON_DELEGATE_PROCEDURE(RegNullaryVoidDl, ());

typedef struct RegAdapterObj {
  int val;
} RegAdapterObj;

static int RegAdapterObj_Get(RegAdapterObj *self) {
  return self ? self->val : -999;
}

static int g_void_nullary_called = 0;
static void RegAdapterObj_Ping(RegAdapterObj *self) {
  g_void_nullary_called += self ? self->val : 1000;
}

DELEGATE_ADAPT_OBJECT_METHOD_NULLARY(TDELEGATE(RegNullaryIntDl), RegAdapterObj,
                                     RegAdapterObj_Get, int)
DELEGATE_ADAPT_OBJECT_METHOD_NULLARY(TDELEGATE(RegNullaryVoidDl), RegAdapterObj,
                                     RegAdapterObj_Ping, void)

/* ========================================================================== */
/* 3. MODULE: EXTENDS offsetof==0, 0-method OBJECTs, Events, COMPARISON_EX,   */
/*    SPACE in OBJECT & PACKAGE, commas in inline bodies, direct MODULE fns   */
/* ========================================================================== */

typedef struct RegPair {
  int a;
  int b;
} RegPair;

#define COSMERON_DISABLE_FT_RegDom_RegFtOff 1

COSMERON_PROTECTED(MODULE(DOMAIN(RegDom), RegMod,
    ISTRUCT(Node, FIELDS(int key;)),
    OBJECT(OnlyFields, FIELDS(int x; int y;)),
    OBJECT(BaseObj,
        FIELDS(int id; int age; const char *name; uint8_t raw[4];),
        EVENT_PROCEDURE(ValueChanged, ((int, prev), (int, next))),
        EVENT_OPERATION(Validate, ((int, code)), 4),
        OPERATION_INLINE(SetId, (int newId), {
          if (!self) return COSMERON_STATUS_CONST(INVALID_ARGUMENT);
          OBJECT_MUTATE(self, RegMod_BaseObj, id, newId, ValueChanged);
          return COSMERON_STATUS_CONST(SUCCESS);
        }),
        CONST_FUNCTION_INLINE(int, GetId, (), { return self->id; }),
        COMPARISON_NUMERIC(CmpAge, age),
        COMPARISON_STRING(CmpName, name),
        COMPARISON_BYTES(CmpRaw, raw),
        SPACE(Extra,
            CONST_FUNCTION_INLINE(int, Sum, (int k), { return self->id + k; })
        )
    ),
    OBJECT(ChildObj, EXTENDS(BaseObj),
        FIELDS(int extra;),
        FUNCTION_INLINE(RegPair, MakePair, (int x, int y), {
          (void)self;
          RegPair p = { .a = x, .b = y };
          return p;
        })
    ),
    OBJECT(ChildEmpty, EXTENDS(BaseObj)),
    PACKAGE(RegPkg,
        EVENT_PROCEDURE(OnBus, ((int, code)), 4),
        SPACE(Inner,
            FUNCTION_INLINE(RegPair, Build, (int x, int y), {
              RegPair p = { .a = x, .b = y };
              return p;
            })
        ),
        VARIANT(Make,
            FUNCTION_INLINE(RegPair, (int x), {
              RegPair p = { .a = x, .b = x };
              return p;
            }),
            FUNCTION_INLINE(RegPair, Two, (int x, int y), {
              RegPair p = { .a = x, .b = y };
              return p;
            })
        )
    ),
    FUNCTION_INLINE(RegPair, DirectPair, (int x, int y), {
      RegPair p = { .a = x, .b = y };
      return p;
    })
));

COSMERON_PROTECTED(MODULE(DOMAIN(RegDom), RegFtOff,
    OBJECT(Box, FIELDS(int a; int b;))
));

COSMERON_PROTECTED(TEMPLATE_ISTRUCT(RegMod, Node, U32, FIELDS(int key;)));

/* ========================================================================== */
/* 4. Standalone OBJECT_DEF with COMPARISON_EX & OBJECT_MUTATE                */
/* ========================================================================== */

COSMERON_PROTECTED(OBJECT_DEF(StandaloneCmpBox,
    FIELDS(int score;),
    EVENT_PROCEDURE(ScoreChanged, ((int, prev), (int, next))),
    COMPARISON_NUMERIC(CmpScore, score),
    OPERATION_INLINE(SetScore, (int nextScore), {
      if (!self) return COSMERON_STATUS_CONST(INVALID_ARGUMENT);
      OBJECT_MUTATE(self, StandaloneCmpBox, score, nextScore, ScoreChanged);
      return COSMERON_STATUS_CONST(SUCCESS);
    })
));

/* ========================================================================== */
/* 5. Templates: autocontained TEMPLATE_IMPLEMENT & >31-row TABLE             */
/* ========================================================================== */

#define TEMPLATE_RegBox(SUFFIX, TYPE)                                          \
  COSMERON_TEMPLATE_STRUCT_DEF(RegTpl, Box, SUFFIX, COSMERON_FIELDS(TYPE val;))

COSMERON_TEMPLATE_IMPLEMENT(RegBox, I32, int32_t);

#define REG_35_TABLE(X)                                                        \
  X((R01, int)) X((R02, int)) X((R03, int)) X((R04, int)) X((R05, int))        \
  X((R06, int)) X((R07, int)) X((R08, int)) X((R09, int)) X((R10, int))        \
  X((R11, int)) X((R12, int)) X((R13, int)) X((R14, int)) X((R15, int))        \
  X((R16, int)) X((R17, int)) X((R18, int)) X((R19, int)) X((R20, int))        \
  X((R21, int)) X((R22, int)) X((R23, int)) X((R24, int)) X((R25, int))        \
  X((R26, int)) X((R27, int)) X((R28, int)) X((R29, int)) X((R30, int))        \
  X((R31, int)) X((R32, int)) X((R33, int)) X((R34, int)) X((R35, int))

COSMERON_TEMPLATE_INSTANTIATE_TABLE(RegBox, REG_35_TABLE);

/* ========================================================================== */
/* 6. Expansion-time TARGET_IS_OBJECT & MODULE_SCOPE on both OBJECT & PACKAGE */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(ScopeTest,
    OBJECT(ObjTarget,
        FIELDS(int v;),
        FUNCTION(int, Get, ())
    ),
    PACKAGE(PkgTarget,
        FUNCTION(int, Double, (int x))
    )
));

#define TARGET_IS_OBJECT 1
MODULE_SCOPE(ScopeTest, ObjTarget)
FUNCTION_IMPLEMENT_EX(ScopeTest_ObjTarget, int, Get, ()) {
  return self ? self->v : 0;
}
MODULE_SCOPE_END()
#undef TARGET_IS_OBJECT

MODULE_SCOPE(ScopeTest, PkgTarget)
FUNCTION_IMPLEMENT_EX(ScopeTest_PkgTarget, int, Double, (int x)) {
  return x * 2;
}
MODULE_SCOPE_END()

/* ========================================================================== */
/* Helpers for tests                                                          */
/* ========================================================================== */

static int g_null_ctx_ok = 0;
static void *NullCtxAlloc(size_t size, void *context) {
  if (context == NULL) g_null_ctx_ok = 1;
  return RegAllocFn(size);
}

static int g_ev_sum = 0;
static void OnValChanged(int prev, int next, void *context) {
  (void)context;
  g_ev_sum += (next - prev);
}

static OPSTATUS OnValidateEven(int code, void *context) {
  (void)context;
  return (code % 2 == 0) ? COSMERON_STATUS_CONST(SUCCESS)
                         : COSMERON_STATUS_CONST(INVALID_ARGUMENT);
}

static int g_bus_code = 0;
static void OnBusEvt(int code, void *context) {
  (void)context;
  g_bus_code = code;
}

static int g_side_effects = 0;
static MODULE_TYPE(RegMod, BaseObj) *GetBaseWithSideEffect(
    MODULE_TYPE(RegMod, BaseObj) *ptr) {
  g_side_effects++;
  return ptr;
}
static int GetIntWithSideEffect(int val) {
  g_side_effects++;
  return val;
}

int main(void) {
  /* 1. void * Callable & Delegate */
  TCALLABLE(RegAllocCb) cbAlloc = RegAllocFn;
  assert(CALLABLE_IS_VALID(cbAlloc));
  assert(CALLABLE_CALL(cbAlloc, 8) == (void *)g_dummy_buf);

  size_t off = 16;
  TDELEGATE(RegAllocDl) dlAlloc =
      NS_JOIN(DELEGATE_FUNC(RegAllocDl), Bind)(RegAllocCtxFn, &off);
  assert(DELEGATE_IS_VALID(dlAlloc));
  assert(DELEGATE_CALL(dlAlloc, 8) == (void *)(g_dummy_buf + 16));

  TDELEGATE(RegAllocDl) dlNull =
      NS_JOIN(DELEGATE_FUNC(RegAllocDl), Bind)(NullCtxAlloc, NULL);
  assert(DELEGATE_CALL(dlNull, 4) == (void *)g_dummy_buf);
  assert(g_null_ctx_ok == 1);

  /* 2. Nullary object method adapter + NULL self safety */
  RegAdapterObj aobj = { .val = 77 };
  TDELEGATE(RegNullaryIntDl) adInt =
      DELEGATE_AS_DELEGATE(RegAdapterObj_Get, &aobj);
  assert(DELEGATE_CALL(adInt) == 77);
  TDELEGATE(RegNullaryIntDl) adIntNull =
      DELEGATE_AS_DELEGATE(RegAdapterObj_Get, NULL);
  assert(DELEGATE_CALL(adIntNull) == -999);

  TDELEGATE(RegNullaryVoidDl) adVoid =
      DELEGATE_AS_DELEGATE(RegAdapterObj_Ping, &aobj);
  DELEGATE_CALL(adVoid);
  TDELEGATE(RegNullaryVoidDl) adVoidNull =
      DELEGATE_AS_DELEGATE(RegAdapterObj_Ping, NULL);
  DELEGATE_CALL(adVoidNull);
  assert(g_void_nullary_called == 1077);

  /* 3. EXTENDS offsetof(base) == 0 & base.api initialized */
  _Static_assert(offsetof(MODULE_TYPE(RegMod, ChildObj), base) == 0,
                 "ChildObj.base must be at offset 0 for OBJECT_AS");
  _Static_assert(offsetof(MODULE_TYPE(RegMod, ChildEmpty), base) == 0,
                 "ChildEmpty.base must be at offset 0 for OBJECT_AS");

  MODULE_TYPE(RegMod, ChildObj) child = {0};
  assert(MODULE_CALL(RegMod, ChildObj, Init, (&child)) ==
         COSMERON_STATUS_CONST(SUCCESS));
  assert(child.base.api != NULL);
  assert(COSMERON_API(OBJECT_AS(&child, MODULE_TYPE(RegMod, BaseObj)),
                      SetId, 42) == COSMERON_STATUS_CONST(SUCCESS));
  assert(COSMERON_API(OBJECT_AS(&child, MODULE_TYPE(RegMod, BaseObj)), GetId) ==
         42);
  assert(MODULE_CALL(RegMod, BaseObj, Extra, Sum, (&child.base, 8)) == 50);

  MODULE_TYPE(RegMod, ChildEmpty) cempty = {0};
  assert(MODULE_CALL(RegMod, ChildEmpty, Init, (&cempty)) ==
         COSMERON_STATUS_CONST(SUCCESS));
  assert(cempty.base.api != NULL);

  /* 4. 0-method OBJECT OnlyFields */
  MODULE_TYPE(RegMod, OnlyFields) ofObj = { .x = 1, .y = 2 };
  assert(MODULE_CALL(RegMod, OnlyFields, Init, (&ofObj)) ==
         COSMERON_STATUS_CONST(SUCCESS));
  assert(ofObj.x == 1 && ofObj.y == 2);

  /* 5. Commas inside inline bodies & direct MODULE function */
  RegPair p1 = COSMERON_API(&child, MakePair, 3, 4);
  RegPair p2 = MODULE_CALL(RegMod, RegPkg, Inner, Build, (5, 6));
  RegPair p3 = MODULE_CALL(RegMod, RegPkg, Make, (7));
  RegPair p4 = MODULE_CALL(RegMod, RegPkg, MakeTwo, (8, 9));
  RegPair p5 = MODULE_CALL(RegMod, DirectPair, (10, 11));
  assert(p1.a == 3 && p1.b == 4);
  assert(p2.a == 5 && p2.b == 6);
  assert(p3.a == 7 && p3.b == 7);
  assert(p4.a == 8 && p4.b == 9);
  assert(p5.a == 10 && p5.b == 11);

  /* 6. Events inside MODULE OBJECT & PACKAGE + single-eval OBJECT_MUTATE */
  MODULE_TYPE(RegMod, BaseObj) b1 = {0};
  MODULE_TYPE(RegMod, BaseObj) b2 = {0};
  assert(MODULE_CALL(RegMod, BaseObj, Init, (&b1)) ==
         COSMERON_STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(RegMod, BaseObj, Init, (&b2)) ==
         COSMERON_STATUS_CONST(SUCCESS));

  TDELEGATE(RegMod_BaseObj_ValueChanged) evDl =
      NS_JOIN(DELEGATE_FUNC(RegMod_BaseObj_ValueChanged), Bind)(OnValChanged,
                                                                NULL);
  assert(COSMERON_API(&b1, ValueChanged_Subscribe, evDl) ==
         COSMERON_STATUS_CONST(SUCCESS));
  g_ev_sum = 0;
  g_side_effects = 0;
  OBJECT_MUTATE(GetBaseWithSideEffect(&b1), RegMod_BaseObj, id,
                GetIntWithSideEffect(15), ValueChanged);
  assert(g_side_effects == 2);
  assert(g_ev_sum == 15);

  TDELEGATE(RegMod_BaseObj_Validate) valDl =
      NS_JOIN(DELEGATE_FUNC(RegMod_BaseObj_Validate), Bind)(OnValidateEven,
                                                            NULL);
  assert(COSMERON_API(&b1, Validate_Subscribe, valDl) ==
         COSMERON_STATUS_CONST(SUCCESS));
  assert(COSMERON_API(&b1, Validate_Emit, 4) == COSMERON_STATUS_CONST(SUCCESS));
  assert(COSMERON_API(&b1, Validate_Emit, 3) ==
         COSMERON_STATUS_CONST(INVALID_ARGUMENT));

  TDELEGATE(RegMod_RegPkg_OnBus) busDl =
      NS_JOIN(DELEGATE_FUNC(RegMod_RegPkg_OnBus), Bind)(OnBusEvt, NULL);
  assert(MODULE_CALL(RegMod, RegPkg, OnBus_Subscribe, (busDl)) ==
         COSMERON_STATUS_CONST(SUCCESS));
  MODULE_CALL(RegMod, RegPkg, OnBus_Emit, (123));
  assert(g_bus_code == 123);

  /* 7. COMPARISON_EX in MODULE OBJECT & OBJECT_DEF + AsComparator */
  b1.age = 20; b1.name = "Alice"; b1.raw[0] = 1;
  b2.age = 30; b2.name = "Bob";   b2.raw[0] = 2;
  assert(COSMERON_API(&b1, CmpAge, &b2) == COMPARISON_CONST(LOWER));
  assert(COSMERON_API(&b1, CmpName, &b2) == COMPARISON_CONST(LOWER));
  assert(COSMERON_API(&b1, CmpRaw, &b2) == COMPARISON_CONST(LOWER));

  TDELEGATE(Comparison) cmpAgeDl = RegMod_BaseObj_CmpAge_AsComparator();
  assert(DELEGATE_CALL(cmpAgeDl, &b2, &b1) == COMPARISON_CONST(HIGHER));

  StandaloneCmpBox scb1 = {0};
  StandaloneCmpBox scb2 = {0};
  assert(StandaloneCmpBox_Init(&scb1) == COSMERON_STATUS_CONST(SUCCESS));
  assert(StandaloneCmpBox_Init(&scb2) == COSMERON_STATUS_CONST(SUCCESS));
  assert(COSMERON_API(&scb1, SetScore, 10) == COSMERON_STATUS_CONST(SUCCESS));
  assert(COSMERON_API(&scb2, SetScore, 20) == COSMERON_STATUS_CONST(SUCCESS));
  assert(COSMERON_API(&scb1, CmpScore, &scb2) == COMPARISON_CONST(LOWER));

  /* 8. MODULE_ITYPED & >31-row TEMPLATE_INSTANTIATE_TABLE */
  RegMod_Internal_Node_U32 inode = { .key = 99 };
  (void)inode;
  MODULE_ITYPED(RegMod, Node, U32) inode2 = { .key = 99 };
  assert(inode2.key == 99);

  MODULE_TYPED(RegTpl, Box, I32) rb32 = { .val = -7 };
  MODULE_TYPED(RegTpl, Box, R35) rb35 = { .val = 35 };
  assert(rb32.val == -7 && rb35.val == 35);

  /* 9. TARGET_IS_OBJECT & MODULE_SCOPE */
  MODULE_TYPE(ScopeTest, ObjTarget) stObj = { .v = 84 };
  assert(MODULE_CALL(ScopeTest, ObjTarget, Get, (&stObj)) == 84);
  assert(MODULE_CALL(ScopeTest, PkgTarget, Double, (21)) == 42);

  /* 10. OBJECT_RESET_ZERO (3-arg & 4-arg domain-disabled) & OBJECT_COPY_API */
  g_side_effects = 0;
  OBJECT_RESET_ZERO(RegMod, BaseObj, GetBaseWithSideEffect(&b1));
  assert(g_side_effects == 1);
  assert(b1.age == 0 && b1.api != NULL);
  OBJECT_COPY_API(RegMod, BaseObj, &b1, &b2);
  assert(b1.api == b2.api);

  MODULE_TYPE(RegFtOff, Box) ftOff = { .a = 10, .b = 20 };
  assert(sizeof(ftOff) == 2 * sizeof(int));
  OBJECT_RESET_ZERO(RegDom, RegFtOff, Box, &ftOff);
  assert(ftOff.a == 0 && ftOff.b == 0);
  OBJECT_COPY_API(RegDom, RegFtOff, Box, &ftOff, &ftOff);

  printf("ModuleRegression tests passed!\n");
  return 0;
}
