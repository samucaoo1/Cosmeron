#include "../../Cosmeron/Core/Condition/Defer.h"
#include "../../Cosmeron/Core/Condition/Exception.h"
#include "../../Cosmeron/Core/Condition/Status.h"
#include "../../Cosmeron/Core/Types/Traits.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
  int steps[8];
  size_t count;
} DeferOrderLog;

typedef struct {
  DeferOrderLog *log;
  int id;
} LogItem;

static void record_step(void *context) {
  LogItem *item = (LogItem *)context;
  assert(item->log->count < 8);
  item->log->steps[item->log->count++] = item->id;
}

typedef struct {
  int value;
  bool disposed;
} CustomResource;

static void dispose_custom_resource(void *instance) {
  CustomResource *res = (CustomResource *)instance;
  res->disposed = true;
}

static const MODULE_TYPE(Type, Traits) kCustomResourceTraits = {
    .name = "CustomResource",
    .size = sizeof(CustomResource),
    .alignment = _Alignof(CustomResource),
    .category = MODULE_CONST(Type, Category, COMPOSITE),
    .flags = MODULE_CONST(Type, TraitFlag, NEEDS_DISPOSE),
    .dispose = dispose_custom_resource,
};

typedef struct {
  DeferOrderLog *log;
  bool failEarly;
} ScopeTestCtx;

static OPSTATUS defer_scope_early_return_body(MODULE_TYPE(Condition, Defer) *defer,
                                              void *context) {
  ScopeTestCtx *ctx = (ScopeTestCtx *)context;
  static LogItem first, second, third;
  first = (LogItem){.log = ctx->log, .id = 1};
  second = (LogItem){.log = ctx->log, .id = 2};
  third = (LogItem){.log = ctx->log, .id = 3};

  MODULE_FUNC(Condition, Defer, Push)(
      defer, NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &first));
  MODULE_FUNC(Condition, Defer, Push)(
      defer, NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &second));

  if (ctx->failEarly) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }

  MODULE_FUNC(Condition, Defer, Push)(
      defer, NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &third));
  return STATUS_CONST(SUCCESS);
}

typedef struct {
  DeferOrderLog *log;
} InnerThrowCtx;

static void inner_throw_with_defer(void *context) {
  InnerThrowCtx *ctx = (InnerThrowCtx *)context;
  LogItem innerFirst = {.log = ctx->log, .id = 2};
  LogItem innerSecond = {.log = ctx->log, .id = 3};

  MODULE_TYPE(Condition, Defer) innerDefer = {0};
  MODULE_FUNC(Condition, Defer, Begin)(&innerDefer);
  MODULE_FUNC(Condition, Defer, Push)(
      &innerDefer,
      NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &innerFirst));
  MODULE_FUNC(Condition, Defer, Push)(
      &innerDefer,
      NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &innerSecond));

  MODULE_FUNC(Condition, Exception, ThrowStatus)(
      STATUS_CONST(GENERIC_ERROR), COSMERON_WHERE, "Unwind inner defers");
}

static void throw_with_traits_defer(void *context) {
  CustomResource *res = (CustomResource *)context;
  MODULE_TYPE(Condition, Defer) defer = {0};
  MODULE_FUNC(Condition, Defer, Begin)(&defer);
  MODULE_FUNC(Condition, Defer, PushTraits)(&defer, &kCustomResourceTraits, res);
  MODULE_FUNC(Condition, Exception, ThrowStatus)(
      STATUS_CONST(GENERIC_ERROR), COSMERON_WHERE, "Dispose via traits on throw");
}

int main(void) {
  /* 1. Manual Begin / Push / End: LIFO order */
  {
    DeferOrderLog log = {0};
    LogItem item1 = {.log = &log, .id = 10};
    LogItem item2 = {.log = &log, .id = 20};
    LogItem item3 = {.log = &log, .id = 30};

    MODULE_TYPE(Condition, Defer) defer = {0};
    MODULE_FUNC(Condition, Defer, Begin)(&defer);
    size_t t1 = MODULE_FUNC(Condition, Defer, Push)(
        &defer, NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &item1));
    size_t t2 = MODULE_FUNC(Condition, Defer, Push)(
        &defer, NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &item2));
    size_t t3 = MODULE_FUNC(Condition, Defer, Push)(
        &defer, NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &item3));

    assert(t1 == 0U && t2 == 1U && t3 == 2U);
    assert(MODULE_FUNC(Condition, Defer, Count)(&defer) == 3U);
    assert(MODULE_FUNC(Condition, Defer, IsActive)(&defer, t2) == true);

    MODULE_FUNC(Condition, Defer, End)(&defer);

    assert(log.count == 3U);
    assert(log.steps[0] == 30);
    assert(log.steps[1] == 20);
    assert(log.steps[2] == 10);
  }

  /* 2. Condition_Defer_Scope: automatic End on early-return and normal return */
  {
    DeferOrderLog earlyLog = {0};
    ScopeTestCtx earlyCtx = {.log = &earlyLog, .failEarly = true};
    assert(MODULE_FUNC(Condition, Defer, Scope)(
               NS(MODULE_DELEGATE_FUNC(Condition, Defer_Body), Bind)(
                   defer_scope_early_return_body, &earlyCtx)) ==
           STATUS_CONST(INVALID_ARGUMENT));
    assert(earlyLog.count == 2U);
    assert(earlyLog.steps[0] == 2);
    assert(earlyLog.steps[1] == 1);

    DeferOrderLog fullLog = {0};
    ScopeTestCtx fullCtx = {.log = &fullLog, .failEarly = false};
    assert(MODULE_FUNC(Condition, Defer, Scope)(
               NS(MODULE_DELEGATE_FUNC(Condition, Defer_Body), Bind)(
                   defer_scope_early_return_body, &fullCtx)) ==
           STATUS_CONST(SUCCESS));
    assert(fullLog.count == 3U);
    assert(fullLog.steps[0] == 3);
    assert(fullLog.steps[1] == 2);
    assert(fullLog.steps[2] == 1);
  }

  /* 3. Cancel & CancelAll */
  {
    DeferOrderLog log = {0};
    LogItem always = {.log = &log, .id = 10};
    LogItem rollback = {.log = &log, .id = 99};

    MODULE_TYPE(Condition, Defer) defer = {0};
    MODULE_FUNC(Condition, Defer, Begin)(&defer);
    MODULE_FUNC(Condition, Defer, Push)(
        &defer, NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &always));
    size_t txToken = MODULE_FUNC(Condition, Defer, Push)(
        &defer, NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &rollback));

    MODULE_FUNC(Condition, Defer, Cancel)(&defer, txToken);
    assert(MODULE_FUNC(Condition, Defer, IsActive)(&defer, txToken) == false);
    MODULE_FUNC(Condition, Defer, End)(&defer);

    assert(log.count == 1U);
    assert(log.steps[0] == 10);

    DeferOrderLog cancelAllLog = {0};
    LogItem skipped = {.log = &cancelAllLog, .id = 77};
    MODULE_TYPE(Condition, Defer) defer2 = {0};
    MODULE_FUNC(Condition, Defer, Begin)(&defer2);
    size_t tok = MODULE_FUNC(Condition, Defer, Push)(
        &defer2, NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &skipped));
    MODULE_FUNC(Condition, Defer, CancelAll)(&defer2);
    assert(MODULE_FUNC(Condition, Defer, IsActive)(&defer2, tok) == false);
    MODULE_FUNC(Condition, Defer, End)(&defer2);
    assert(cancelAllLog.count == 0U);
  }

  /* 4. Watermark isolation with Condition_Exception_Try */
  {
    DeferOrderLog log = {0};
    LogItem outerItem = {.log = &log, .id = 1};
    InnerThrowCtx innerCtx = {.log = &log};

    MODULE_TYPE(Condition, Defer) outerDefer = {0};
    MODULE_FUNC(Condition, Defer, Begin)(&outerDefer);
    MODULE_FUNC(Condition, Defer, Push)(
        &outerDefer,
        NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &outerItem));

    MODULE_TYPE(Condition, Error) err = {0};
    OPSTATUS st = MODULE_FUNC(Condition, Exception, Try)(
        NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
            inner_throw_with_defer, &innerCtx),
        &err);
    assert(st == STATUS_CONST(GENERIC_ERROR));

    /* Inner defers must have unwound, outer defer must NOT have run yet */
    assert(log.count == 2U);
    assert(log.steps[0] == 3);
    assert(log.steps[1] == 2);

    MODULE_FUNC(Condition, Defer, End)(&outerDefer);
    assert(log.count == 3U);
    assert(log.steps[2] == 1);
  }

  /* 5. PushTraits on normal exit and on Exception_ThrowStatus */
  {
    CustomResource res = {.value = 123, .disposed = false};
    MODULE_TYPE(Condition, Defer) defer = {0};
    MODULE_FUNC(Condition, Defer, Begin)(&defer);
    MODULE_FUNC(Condition, Defer, PushTraits)(&defer, &kCustomResourceTraits, &res);
    MODULE_FUNC(Condition, Defer, End)(&defer);
    assert(res.value == 123);
    assert(res.disposed == true);

    CustomResource thrownRes = {.value = 77, .disposed = false};
    OPSTATUS st = MODULE_FUNC(Condition, Exception, Try)(
        NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
            throw_with_traits_defer, &thrownRes),
        NULL);
    assert(st == STATUS_CONST(GENERIC_ERROR));
    assert(thrownRes.disposed == true);
  }

  /* 6. Out-of-order Defer_End & double Defer_Begin safety */
  {
    DeferOrderLog log = {0};
    LogItem item1 = {.log = &log, .id = 1};
    LogItem item2 = {.log = &log, .id = 2};

    MODULE_TYPE(Condition, Defer) d1 = {0};
    MODULE_TYPE(Condition, Defer) d2 = {0};
    MODULE_FUNC(Condition, Defer, Begin)(&d1);
    MODULE_FUNC(Condition, Defer, Push)(
        &d1, NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &item1));
    MODULE_FUNC(Condition, Defer, Begin)(&d2);
    MODULE_FUNC(Condition, Defer, Push)(
        &d2, NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &item2));

    /* End d1 out of order before d2 */
    MODULE_FUNC(Condition, Defer, End)(&d1);
    assert(log.count == 1U && log.steps[0] == 1);

    /* Double Begin on d2 must not create a self-cycle */
    MODULE_FUNC(Condition, Defer, Begin)(&d2);
    MODULE_FUNC(Condition, Defer, Push)(
        &d2, NS(MODULE_DELEGATE_FUNC(Condition, Defer_Action), Bind)(record_step, &item2));
    MODULE_FUNC(Condition, Defer, End)(&d2);
    assert(log.count == 2U && log.steps[1] == 2);
  }

  return 0;
}
