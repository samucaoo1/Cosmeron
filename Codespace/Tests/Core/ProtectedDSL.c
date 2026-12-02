#include "Cosmeron/Core/Algorithm/Comparison.h"
#include "Cosmeron/Core/Condition/Status.h"
#include "Cosmeron/Core/Module/Module.h"
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* 1. Verify legacy unnamespaced ultra-short macros are completely absent */
#if defined(NAME) || defined(SHORT) || defined(MODE) || defined(CASE) ||       \
    defined(TABLE) || defined(PLAIN) || defined(QUALIFIED) ||                  \
    defined(NAME_ONLY) || defined(NAME_VALUE) || defined(QUALIFIED_NAME)
#error "Legacy unnamespaced ultra-short macros leaked into global namespace!"
#endif

/* 2. Remove all short declarative DSL macros before using COSMERON_PROTECTED */
#undef MODULE
#undef TEMPLATE_MODULE
#undef MODULE_IMPLEMENT
#undef DOMAIN
#undef OBJECT
#undef OBJECT_DEF
#undef OBJECT_EXTENDS
#undef OBJECT_IMPLEMENT
#undef OBJECT_IMPLEMENT_INLINE
#undef OBJECT_IMPLEMENT_EX
#undef PACKAGE
#undef PACKAGE_DEF
#undef PACKAGE_IMPLEMENT
#undef PACKAGE_IMPLEMENT_EX
#undef STRUCT
#undef STRUCT_DEF
#undef ISTRUCT
#undef ISTRUCT_DEF
#undef INTERNAL
#undef INTERNAL_EX
#undef INTERNAL_DEF
#undef INTERNAL_DEF_EX
#undef INTERNAL_IMPLEMENT
#undef INTERNAL_IMPLEMENT_EX
#undef EXTENDS
#undef FIELDS
#undef NO_FUNCTION_TABLE
#undef SPACE
#undef VARIANT
#undef ENUM
#undef ENUM_EX
#undef ENUM_DEF
#undef ENUM_DEF_EX
#undef ENUM_DEF_DIRECT
#undef IENUM_DEF
#undef IENUM_DEF_EX
#undef CALLABLE
#undef DELEGATE
#undef TCALLABLE
#undef TDELEGATE
#undef CALLABLE_FUNC
#undef CALLABLE_CALL
#undef CALLABLE_INVOKE
#undef CALLABLE_IS_VALID
#undef CALLABLE_EMPTY
#undef CALLABLE_FUNCTION
#undef CALLABLE_PROCEDURE
#undef CALLABLE_OPERATION
#undef CALLABLE_PREDICATE
#undef CALLABLE_COMPARISON
#undef CALLABLE_SCOPED_FUNCTION
#undef CALLABLE_SCOPED_PROCEDURE
#undef CALLABLE_SCOPED_OPERATION
#undef CALLABLE_SCOPED_PREDICATE
#undef CALLABLE_SCOPED_COMPARISON
#undef DELEGATE_FUNC
#undef DELEGATE_CALL
#undef DELEGATE_INVOKE
#undef DELEGATE_IS_VALID
#undef DELEGATE_EMPTY
#undef DELEGATE_FUNCTION
#undef DELEGATE_PROCEDURE
#undef DELEGATE_OPERATION
#undef DELEGATE_PREDICATE
#undef DELEGATE_COMPARISON
#undef DELEGATE_SCOPED_FUNCTION
#undef DELEGATE_SCOPED_PROCEDURE
#undef DELEGATE_SCOPED_OPERATION
#undef DELEGATE_SCOPED_PREDICATE
#undef DELEGATE_SCOPED_COMPARISON
#undef OPERATION
#undef CONST_OPERATION
#undef OPERATION_INLINE
#undef CONST_OPERATION_INLINE
#undef FUNCTION
#undef CONST_FUNCTION
#undef FUNCTION_INLINE
#undef CONST_FUNCTION_INLINE
#undef PROCEDURE
#undef CONST_PROCEDURE
#undef PROCEDURE_INLINE
#undef CONST_PROCEDURE_INLINE
#undef PREDICATE
#undef CONST_PREDICATE
#undef PREDICATE_INLINE
#undef CONST_PREDICATE_INLINE
#undef COMPARISON
#undef CONST_COMPARISON
#undef COMPARISON_INLINE
#undef CONST_COMPARISON_INLINE
#undef MUTABLE_COMPARISON
#undef MUTABLE_COMPARISON_INLINE
#undef COMPARISON_EX
#undef COMPARISON_NUMERIC
#undef COMPARISON_STRING
#undef COMPARISON_BYTES
#undef EVENT_PROCEDURE
#undef EVENT_OPERATION
#undef OBJECT_MUTATE
#undef OBJECT_CALL
#undef OBJECT_CALL_0
#undef OBJECT_AS
#undef API
#undef PACKAGE_CALL
#undef PACKAGE_CALL_0
#undef PACKAGE_API
#undef OBJECT_SCOPE
#undef OBJECT_SCOPE_END
#undef PACKAGE_SCOPE
#undef PACKAGE_SCOPE_END
#undef MODULE_SCOPE
#undef MODULE_SCOPE_END
#undef SPACE_SCOPE
#undef SPACE_SCOPE_END
#undef VARIANT_SCOPE
#undef VARIANT_SCOPE_END
#undef TEMPLATE_OBJECT
#undef TEMPLATE_OBJECT_DEF
#undef TEMPLATE_OBJECT_ROOT
#undef TEMPLATE_PACKAGE
#undef TEMPLATE_PACKAGE_DEF
#undef TEMPLATE_STRUCT
#undef TEMPLATE_STRUCT_DEF
#undef TEMPLATE_ISTRUCT
#undef TEMPLATE_ISTRUCT_DEF
#undef TEMPLATE_WIDTH_OBJECT
#undef TEMPLATE_WIDTH_OBJECT_ROOT
#undef TEMPLATE_WIDTH_PACKAGE
#undef TEMPLATE_WIDTH_STRUCT
#undef TEMPLATE_DECLARE
#undef TEMPLATE_IMPLEMENT
#undef TEMPLATE_INSTANTIATE
#undef TEMPLATE_INSTANTIATE_TABLE
#undef METHOD
#undef CONST_METHOD
#undef METHOD_CONST
#undef METHOD_INLINE
#undef CONST_METHOD_INLINE
#undef METHOD_CONST_INLINE
#undef INLINE_FUNCTION
#undef STATUS_CONST

/* 3. Shadow all DSL keywords with live C identifiers to prove zero leakage */
enum ProtectedDslShadowKeywords {
  NAME = 1,
  SHORT,
  MODE,
  CASE,
  TABLE,
  PLAIN,
  QUALIFIED,
  NAME_ONLY,
  NAME_VALUE,
  QUALIFIED_NAME,
  MODULE,
  DOMAIN,
  OBJECT,
  PACKAGE,
  STRUCT,
  ISTRUCT,
  INTERNAL,
  EXTENDS,
  FIELDS,
  NO_FUNCTION_TABLE,
  SPACE,
  VARIANT,
  ENUM,
  ENUM_EX,
  CALLABLE,
  DELEGATE,
  OPERATION,
  CONST_OPERATION,
  FUNCTION,
  CONST_FUNCTION,
  PROCEDURE,
  CONST_PROCEDURE,
  PREDICATE,
  CONST_PREDICATE,
  COMPARISON,
  CONST_COMPARISON,
  EVENT_PROCEDURE,
  EVENT_OPERATION
};

/* 4. X-Macro tables for enums and template table tests */
#define APP_KIND_TABLE(X)                                                      \
  X((NONE, 0))                                                                 \
  X((HERO, 1))                                                                 \
  X((BOSS, 2))

#define APP_MODE_TABLE(X)                                                      \
  X((IDLE, 10))                                                                \
  X((ACTIVE, 20))

#define TPL_TEST_TABLE(X)                                                      \
  X((I32, int32_t))                                                            \
  X((U64, uint64_t))

/* 5. Module Declaration with DOMAIN, OBJECT, PACKAGE, STRUCT, ISTRUCT, INTERNAL */
COSMERON_PROTECTED(
    MODULE(DOMAIN(App), Player,
           ENUM(Kind, APP_KIND_TABLE),
           ENUM_EX(Mode, APP_MODE_TABLE, QUALIFIED),
           STRUCT(Stats, FIELDS(int hp; int mp;)),
           ISTRUCT(Scratch, FIELDS(int tmp;)),
           INTERNAL(FUNCTION_INLINE(int, ClampHp, (int v), {
                      return v < 0 ? 0 : v;
                    })),
           INTERNAL_EX(Math, FUNCTION_INLINE(int, Add, (int a, int b), {
                         return a + b;
                       })),
           PACKAGE(Utils,
                   SPACE(Math, FUNCTION(int, Double, (int x))),
                   VARIANT(Scale,
                           FUNCTION_INLINE(int, (int x), { return x * 2; }),
                           FUNCTION_INLINE(int, By, (int x, int k), {
                             return x * k;
                           }))),
           OBJECT(State,
                  FIELDS(int hp; int level;),
                  ENUM(Tag, APP_KIND_TABLE, NAME_ONLY),
                  OPERATION(Damage, (int amount)),
                  CONST_FUNCTION_INLINE(int, GetHp, (), { return self->hp; }),
                  PREDICATE(IsAlive, ()),
                  PROCEDURE_INLINE(LevelUp, (), { self->level += 1; }),
                  COMPARISON_NUMERIC(CompareLevel, level),
                  CALLABLE(FUNCTION(int, Transform, (int v))),
                  DELEGATE(PROCEDURE(OnEvent, (int code)))),
           OBJECT(Lite,
                  FIELDS(int value;),
                  NO_FUNCTION_TABLE,
                  FUNCTION_INLINE(int, Get, (), { return self->value; })),
           OBJECT(Boss, EXTENDS(State),
                  FIELDS(int phase;),
                  OPERATION_INLINE(Advance, (), {
                    if (!self)
                      return COSMERON_STATUS_CONST(INVALID_ARGUMENT);
                    self->phase += 1;
                    return COSMERON_STATUS_CONST(SUCCESS);
                  })),
           OBJECT(Solo, OPERATION(Ping, ())),
           FUNCTION(int, Version, ())));

/* 6. Module Implementation inside COSMERON_PROTECTED */
COSMERON_PROTECTED(
    MODULE_IMPLEMENT(
        DOMAIN(App), Player,
        PACKAGE(Utils,
                SPACE(Math, FUNCTION_INLINE(int, Double, (int x), {
                        return x * 2;
                      }))),
        OBJECT(State,
               OPERATION_INLINE(Damage, (int amount), {
                 if (!self || amount < 0)
                   return COSMERON_STATUS_CONST(INVALID_ARGUMENT);
                 self->hp = COSMERON_ICALL(Player, ClampHp, (self->hp - amount));
                 return COSMERON_STATUS_CONST(SUCCESS);
               }),
               PREDICATE_INLINE(IsAlive, (), {
                 return self != NULL && self->hp > 0;
               })),
        OBJECT(Solo,
               OPERATION_INLINE(Ping, (), {
                 return self ? COSMERON_STATUS_CONST(SUCCESS)
                             : COSMERON_STATUS_CONST(INVALID_ARGUMENT);
               })),
        FUNCTION_INLINE(int, Version, (), { return 7; })));

/* 7. No-Domain Module Declaration & Implementation */
COSMERON_PROTECTED(
    MODULE(PlainMod,
           STRUCT(Pair, FIELDS(int a; int b;)),
           PACKAGE(Ops, NO_FUNCTION_TABLE,
                   FUNCTION(int, Sum, (int a, int b)))));

COSMERON_PROTECTED(
    MODULE_IMPLEMENT(
        PlainMod,
        PACKAGE(Ops, FUNCTION_INLINE(int, Sum, (int a, int b), {
                  return a + b;
                }))));

/* 8. Standalone OBJECT_DEF, OBJECT_EXTENDS, PACKAGE_DEF, ENUM_DEF_EX */
COSMERON_PROTECTED(
    OBJECT_DEF(StandaloneBox,
               FIELDS(int v;),
               FUNCTION_INLINE(int, Read, (), { return self->v; }),
               EVENT_PROCEDURE(Changed, ((int, prev), (int, next)))));
COSMERON_PROTECTED(OBJECT_IMPLEMENT(StandaloneBox));

COSMERON_PROTECTED(
    OBJECT_EXTENDS(StandaloneChildBox, StandaloneBox,
                   FIELDS(int extra;),
                   FUNCTION_INLINE(int, Total, (), {
                     return self->base.v + self->extra;
                   })));
COSMERON_PROTECTED(OBJECT_IMPLEMENT(StandaloneChildBox));

COSMERON_PROTECTED(
    PACKAGE_DEF(StandalonePkg,
                FUNCTION_INLINE(int, Triple, (int x), { return x * 3; }),
                EVENT_OPERATION(Check, ((int, x)))));
COSMERON_PROTECTED(PACKAGE_IMPLEMENT(StandalonePkg));

COSMERON_PROTECTED(
    ENUM_DEF_EX(StandaloneTarget, Rank, APP_KIND_TABLE, QUALIFIED_NAME))

/* 9. .def-style Template Engine with COSMERON_PROTECTED */
#define TEMPLATE_TplBox_Entry(SUFFIX, TYPE)                                    \
  COSMERON_PROTECTED(                                                          \
      TEMPLATE_STRUCT(TplBox, Entry, SUFFIX, FIELDS(TYPE value;)))

COSMERON_TEMPLATE_INSTANTIATE_TABLE(TplBox, Entry, TPL_TEST_TABLE);

COSMERON_PROTECTED(
    TEMPLATE_OBJECT(TplBox, Cell, Int,
                    FIELDS(int val;),
                    FUNCTION_INLINE(int, Read, (), { return self->val; })));

COSMERON_PROTECTED(
    TEMPLATE_PACKAGE(TplBox, Math, Int, NO_FUNCTION_TABLE,
                     FUNCTION_INLINE(int, Square, (int x), { return x * x; })));

static int gLastPrev = 0;
static int gLastNext = 0;

static void OnBoxChanged(int prev, int next, void *context) {
  int *calls = (int *)context;
  (*calls)++;
  gLastPrev = prev;
  gLastNext = next;
}

static OPSTATUS OnPkgCheckOk(int x, void *context) {
  int *acc = (int *)context;
  *acc += x;
  return COSMERON_STATUS_CONST(SUCCESS);
}

static OPSTATUS OnPkgCheckFail(int x, void *context) {
  (void)x;
  (void)context;
  return COSMERON_STATUS_CONST(INVALID_ARGUMENT);
}

static int DoubleTransform(int v) { return v * 2; }
static void RecordEvent(int code, void *context) { *(int *)context = code; }

int main(void) {
  /* Verify shadowed enum identifiers did not break and remain usable as C values */
  assert(MODULE == 11 && PLAIN == 6 && QUALIFIED == 7);

  /* Domain-organized Module (App/Player) */
  COSMERON_TYPE(Player, Stats) stats = {.hp = 100, .mp = 50};
  assert(stats.hp == 100 && stats.mp == 50);

  COSMERON_ITYPE(Player, Scratch) scratch = {.tmp = 42};
  assert(scratch.tmp == 42);
  assert(COSMERON_ICALL(Player, ClampHp, (-10)) == 0);
  assert(COSMERON_ICALL(Player, Math, Add, (19, 23)) == 42);

  /* Enum presets */
  assert(COSMERON_CONST(Player, HERO) == 1);
  assert(COSMERON_CONST(Player, Mode, ACTIVE) == 20);
  assert(COSMERON_CONST(Player, State, BOSS) == 2);
  assert(COSMERON_CONST(StandaloneTarget, Rank, HERO) == 1);

  /* Package + SPACE + VARIANT */
  assert(COSMERON_CALL(Player, Utils, Math, Double, (6)) == 12);
  assert(COSMERON_CALL(Player, Utils, Scale, (5)) == 10);
  assert(COSMERON_CALL(Player, Utils, ScaleBy, (5, 4)) == 20);
  assert(COSMERON_CALL(Player, Version, ()) == 7);

  /* Object + FunctionTable + SPACE/ENUM/CALLABLE/DELEGATE/COMPARISON_NUMERIC */
  COSMERON_TYPE(Player, State) st = {0};
  assert(COSMERON_CALL(Player, State, Init, (&st)) ==
         COSMERON_STATUS_CONST(SUCCESS));
  st.hp = 50;
  st.level = 1;
  assert(COSMERON_API(&st, GetHp) == 50);
  assert(COSMERON_OBJECT_CALL(&st, Damage, 20) ==
         COSMERON_STATUS_CONST(SUCCESS));
  assert(st.hp == 30);
  assert(COSMERON_API(&st, IsAlive));
  COSMERON_API(&st, LevelUp);
  assert(st.level == 2);
  assert(COSMERON_OBJECT_CALL(&st, Damage, 99) ==
         COSMERON_STATUS_CONST(SUCCESS));
  assert(st.hp == 0);
  assert(!COSMERON_API(&st, IsAlive));

  COSMERON_TYPE(Player, State) stOther = {0};
  COSMERON_CALL(Player, State, Init, (&stOther));
  stOther.level = 5;
  assert(COSMERON_CALL(Player, State, CompareLevel, (&st, &stOther)) < 0);

  COSMERON_MODULE_CALLABLE(Player, State, Transform) cb = DoubleTransform;
  assert(COSMERON_CALLABLE_IS_VALID(cb));
  assert(COSMERON_CALLABLE_CALL(cb, 11) == 22);

  int recorded = 0;
  COSMERON_MODULE_DELEGATE(Player, State, OnEvent)
  dl = COSMERON_NS(COSMERON_MODULE_DELEGATE_FUNC(Player, State, OnEvent),
                   Bind)(RecordEvent, &recorded);
  assert(COSMERON_DELEGATE_IS_VALID(dl));
  COSMERON_DELEGATE_CALL(dl, 77);
  assert(recorded == 77);

  /* NO_FUNCTION_TABLE object */
  COSMERON_TYPE(Player, Lite) lite = {.value = 88};
  assert(sizeof(lite) == sizeof(int));
  assert(COSMERON_CALL(Player, Lite, Init, (&lite)) ==
         COSMERON_STATUS_CONST(SUCCESS));
  assert(COSMERON_CALL(Player, Lite, Get, (&lite)) == 88);

  /* EXTENDS object */
  COSMERON_TYPE(Player, Boss) boss = {0};
  assert(COSMERON_CALL(Player, Boss, Init, (&boss)) ==
         COSMERON_STATUS_CONST(SUCCESS));
  boss.base.hp = 500;
  boss.phase = 1;
  assert(COSMERON_API(&boss, Advance) == COSMERON_STATUS_CONST(SUCCESS));
  assert(boss.phase == 2 && boss.base.hp == 500);

  /* Single-item OBJECT (no FIELDS, 1 method) */
  COSMERON_TYPE(Player, Solo) solo = {0};
  assert(COSMERON_CALL(Player, Solo, Init, (&solo)) ==
         COSMERON_STATUS_CONST(SUCCESS));
  assert(COSMERON_OBJECT_CALL_0(&solo, Ping) ==
         COSMERON_STATUS_CONST(SUCCESS));

  /* No-domain module */
  COSMERON_TYPE(PlainMod, Pair) pair = {.a = 3, .b = 4};
  assert(COSMERON_CALL(PlainMod, Ops, Sum, (pair.a, pair.b)) == 7);

  /* Standalone OBJECT_DEF + OBJECT_EXTENDS + Events */
  StandaloneBox box = {0};
  assert(COSMERON_NS(StandaloneBox, Init)(&box) ==
         COSMERON_STATUS_CONST(SUCCESS));
  box.v = 15;
  assert(COSMERON_API(&box, Read) == 15);

  int boxEventCount = 0;
  COSMERON_TDELEGATE(COSMERON_NS(StandaloneBox, Changed))
  boxListener =
      COSMERON_NS(COSMERON_DELEGATE_FUNC(COSMERON_NS(StandaloneBox, Changed)),
                  Bind)(OnBoxChanged, &boxEventCount);
  assert(COSMERON_NS(StandaloneBox, Changed, Subscribe)(&box, boxListener) ==
         COSMERON_STATUS_CONST(SUCCESS));
  COSMERON_NS(StandaloneBox, Changed, Emit)(&box, 10, 15);
  assert(boxEventCount == 1 && gLastPrev == 10 && gLastNext == 15);

  StandaloneChildBox child = {0};
  assert(COSMERON_NS(StandaloneChildBox, Init)(&child) ==
         COSMERON_STATUS_CONST(SUCCESS));
  child.base.v = 20;
  child.extra = 5;
  assert(COSMERON_API(&child, Total) == 25);

  /* Standalone PACKAGE_DEF + fallible event short-circuit */
  assert(COSMERON_PACKAGE_CALL(StandalonePkg, Triple, 4) == 12);
  int pkgAcc = 0;
  COSMERON_TDELEGATE(COSMERON_NS(StandalonePkg, Check))
  okDl = COSMERON_NS(COSMERON_DELEGATE_FUNC(COSMERON_NS(StandalonePkg, Check)),
                     Bind)(OnPkgCheckOk, &pkgAcc);
  COSMERON_TDELEGATE(COSMERON_NS(StandalonePkg, Check))
  failDl = COSMERON_NS(COSMERON_DELEGATE_FUNC(COSMERON_NS(StandalonePkg, Check)),
                       Bind)(OnPkgCheckFail, NULL);
  assert(COSMERON_NS(StandalonePkg, Check, Subscribe)(okDl) ==
         COSMERON_STATUS_CONST(SUCCESS));
  assert(COSMERON_NS(StandalonePkg, Check, Emit)(9) ==
         COSMERON_STATUS_CONST(SUCCESS));
  assert(pkgAcc == 9);
  assert(COSMERON_NS(StandalonePkg, Check, Subscribe)(failDl) ==
         COSMERON_STATUS_CONST(SUCCESS));
  assert(COSMERON_NS(StandalonePkg, Check, Emit)(3) ==
         COSMERON_STATUS_CONST(INVALID_ARGUMENT));
  assert(pkgAcc == 12);

  /* .def-style templates via COSMERON_PROTECTED */
  COSMERON_TYPED(TplBox, Entry, I32) e32 = {.value = -5};
  COSMERON_TYPED(TplBox, Entry, U64) e64 = {.value = 99ULL};
  assert(e32.value == -5 && e64.value == 99ULL);

  COSMERON_TYPED(TplBox, Cell, Int) cell = {0};
  assert(COSMERON_CALL(TplBox, Cell, Int, Init, (&cell)) ==
         COSMERON_STATUS_CONST(SUCCESS));
  cell.val = 123;
  assert(COSMERON_API(&cell, Read) == 123);
  assert(COSMERON_CALL(TplBox, Math, Int, Square, (9)) == 81);

  printf("ProtectedDSL tests passed!\n");
  return 0;
}
