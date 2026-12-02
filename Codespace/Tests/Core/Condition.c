#include "../../Cosmeron/Core/Condition/Error.h"
#include "../../Cosmeron/Core/Condition/Panic.h"
#include "../../Cosmeron/Core/Condition/Exception.h"
#include "../../Cosmeron/Core/Diagnostic/Context.h"
#include "../../Cosmeron/Core/Condition/Status.h"

#include <assert.h>
#include <string.h>

typedef struct {
  bool triggered;
  MODULE_ENUM(Condition, PanicKind) lastKind;
  char lastMessage[256];
  char lastExpression[256];
  uint32_t lastLine;
} TestPanicState;

static void test_panic_handler(const MODULE_TYPE(Condition, Panic_Info) *info, void *context) {
  TestPanicState *state = (TestPanicState *)context;
  state->triggered = true;
  state->lastKind = info->kind;
  state->lastLine = info->location.line;
  if (info->message) {
    strncpy(state->lastMessage, info->message, sizeof(state->lastMessage) - 1);
    state->lastMessage[sizeof(state->lastMessage) - 1] = '\0';
  } else {
    state->lastMessage[0] = '\0';
  }
  if (info->expression) {
    strncpy(state->lastExpression, info->expression, sizeof(state->lastExpression) - 1);
    state->lastExpression[sizeof(state->lastExpression) - 1] = '\0';
  } else {
    state->lastExpression[0] = '\0';
  }
}

static void test_cleanup_handler(void *context) {
  bool *cleaned = (bool *)context;
  *cleaned = true;
}

typedef struct {
  bool tryRan;
  bool catchRan;
  bool finallyRan;
  bool cleanupRan;
  bool shouldThrow;
  bool rethrow;
  OPSTATUS statusToThrow;
  const char *messageToThrow;
} ExceptionTestCtx;

static void exc_action_normal(void *context) {
  ExceptionTestCtx *ctx = (ExceptionTestCtx *)context;
  ctx->tryRan = true;
}

static void exc_action_throw(void *context) {
  ExceptionTestCtx *ctx = (ExceptionTestCtx *)context;
  ctx->tryRan = true;
  if (ctx->shouldThrow) {
    MODULE_FUNC(Condition, Exception, ThrowStatus)(
        ctx->statusToThrow, COSMERON_WHERE, ctx->messageToThrow);
    ctx->tryRan = false; /* unreachable */
  }
}

static void exc_action_with_cleanup(void *context) {
  ExceptionTestCtx *ctx = (ExceptionTestCtx *)context;
  ctx->tryRan = true;
  MODULE_DELEGATE(Condition, Exception_Action) cleanupCb =
      NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
          test_cleanup_handler, &ctx->cleanupRan);
  MODULE_FUNC(Condition, Exception, RegisterCleanup)(cleanupCb);
  MODULE_FUNC(Condition, Exception, ThrowStatus)(
      STATUS_CONST(OUT_OF_MEMORY), COSMERON_WHERE, "Allocation exhausted");
}

static void exc_catcher_record(const MODULE_TYPE(Condition, Error) *error,
                               void *context) {
  ExceptionTestCtx *ctx = (ExceptionTestCtx *)context;
  ctx->catchRan = true;
  assert(error != NULL);
  assert(MODULE_FUNC(Condition, Exception, CurrentError)() != NULL);
  assert(MODULE_FUNC(Condition, Exception, CurrentError)()->code == error->code);
  if (ctx->rethrow) {
    MODULE_FUNC(Condition, Exception, Rethrow)();
  }
}

static void exc_finally_record(void *context) {
  ExceptionTestCtx *ctx = (ExceptionTestCtx *)context;
  ctx->finallyRan = true;
}

typedef struct {
  MODULE_TYPE(Condition, Error) err;
  bool mutatedInCleanup;
} ThrowMutateCtx;

static void exc_cleanup_mutate_error(void *context) {
  ThrowMutateCtx *ctx = (ThrowMutateCtx *)context;
  ctx->mutatedInCleanup = true;
  MODULE_FUNC(Condition, Error, Create)(
      &ctx->err, STATUS_CONST(GENERIC_ERROR), "Clobbered");
}

static void exc_action_throw_mutated(void *context) {
  ThrowMutateCtx *ctx = (ThrowMutateCtx *)context;
  MODULE_FUNC(Condition, Error, Create)(
      &ctx->err, STATUS_CONST(OUT_OF_RANGE), "Original error");
  MODULE_FUNC(Condition, Exception, RegisterCleanup)(
      NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
          exc_cleanup_mutate_error, ctx));
  MODULE_FUNC(Condition, Exception, Throw)(&ctx->err);
}

static void exc_catcher_throw_new(const MODULE_TYPE(Condition, Error) *error,
                                  void *context) {
  ExceptionTestCtx *ctx = (ExceptionTestCtx *)context;
  (void)error;
  ctx->catchRan = true;
  MODULE_FUNC(Condition, Exception, ThrowStatus)(
      STATUS_CONST(ALREADY_EXISTS), COSMERON_WHERE, "Thrown from onCatch");
}

static void exc_inner_catch_throws(void *context) {
  ExceptionTestCtx *inner = (ExceptionTestCtx *)context;
  MODULE_TYPE(Condition, Exception_Scope) innerScope = {
      .tryAction = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
          exc_action_throw, inner),
      .onCatch = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Catcher), Bind)(
          exc_catcher_throw_new, inner),
      .onFinally = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
          exc_finally_record, inner),
  };
  (void)MODULE_FUNC(Condition, Exception, TryScope)(innerScope, NULL);
}

typedef struct {
  ExceptionTestCtx *outer;
  ExceptionTestCtx *inner;
} NestedExceptionCtx;

static void exc_nested_outer_action(void *context) {
  NestedExceptionCtx *nested = (NestedExceptionCtx *)context;
  nested->outer->tryRan = true;

  MODULE_TYPE(Condition, Exception_Scope) innerScope = {
      .tryAction = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
          exc_action_throw, nested->inner),
      .onCatch = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Catcher), Bind)(
          exc_catcher_record, nested->inner),
      .onFinally = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
          exc_finally_record, nested->inner),
  };
  (void)MODULE_FUNC(Condition, Exception, TryScope)(innerScope, NULL);
}

int main(void) {
  /* 1. TError object operations and queries */
  MODULE_TYPE(Condition, Error) err;
  assert(MODULE_FUNC(Condition, Error, Init)(&err) == STATUS_CONST(SUCCESS));
#if !defined(CONDITION_DISABLE_FUNCTION_TABLE)
  assert(err.api != NULL);
#endif

  /* Create with custom message */
  assert(MODULE_FUNC(Condition, Error, Create)(&err, STATUS_CONST(INVALID_ARGUMENT), "Custom invalid arg") ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, Code)(&err) == STATUS_CONST(INVALID_ARGUMENT));
  assert(strcmp(MODULE_FUNC(Condition, Error, Message)(&err), "Custom invalid arg") == 0);
  assert(MODULE_FUNC(Condition, Error, Is)(&err, STATUS_CONST(INVALID_ARGUMENT)) == true);
  assert(MODULE_FUNC(Condition, Error, Is)(&err, STATUS_CONST(OUT_OF_RANGE)) == false);
  assert(MODULE_FUNC(Condition, Error, IsSuccess)(&err) == false);
  assert(MODULE_FUNC(Condition, Error, IsFailure)(&err) == true);
  assert(MODULE_FUNC(Condition, Error, Category)(&err) == STATUS_CONST(CATEGORY_GENERIC));
  assert(MODULE_FUNC(Condition, Error, IsCategory)(&err, STATUS_CONST(CATEGORY_GENERIC)) == true);
  assert(MODULE_FUNC(Condition, Error, IsCategory)(&err, STATUS_CONST(CATEGORY_MEMORY)) == false);

#if !defined(CONDITION_DISABLE_FUNCTION_TABLE)
  /* Calling via OBJECT_CALL */
  assert(OBJECT_CALL(&err, Is, STATUS_CONST(INVALID_ARGUMENT)) == true);
  assert(OBJECT_CALL_0(&err, IsFailure) == true);
  assert(strcmp(OBJECT_CALL_0(&err, Message), "Custom invalid arg") == 0);

  /* Calling via FunctionTable api pointer */
  assert(err.api->Is(&err, STATUS_CONST(INVALID_ARGUMENT)) == true);
  assert(strcmp(err.api->Message(&err), "Custom invalid arg") == 0);
#endif

  /* FromStatus: message defaults to Status_Message */
  assert(MODULE_FUNC(Condition, Error, FromStatus)(&err, STATUS_CONST(OUT_OF_MEMORY)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, Code)(&err) == STATUS_CONST(OUT_OF_MEMORY));
  assert(strcmp(MODULE_FUNC(Condition, Error, Message)(&err), "Out of memory") == 0);
  assert(MODULE_FUNC(Condition, Error, Category)(&err) == STATUS_CONST(CATEGORY_MEMORY));
  assert(MODULE_FUNC(Condition, Error, IsCategory)(&err, STATUS_CONST(CATEGORY_MEMORY)) == true);

  /* Clear resets to SUCCESS */
  MODULE_FUNC(Condition, Error, Clear)(&err);
  assert(MODULE_FUNC(Condition, Error, Code)(&err) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, IsSuccess)(&err) == true);
  assert(MODULE_FUNC(Condition, Error, IsFailure)(&err) == false);
  assert(strcmp(MODULE_FUNC(Condition, Error, Message)(&err), "Success") == 0);

  /* NULL receiver safety */
  assert(MODULE_FUNC(Condition, Error, Code)(NULL) == STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Condition, Error, IsSuccess)(NULL) == false);
  assert(MODULE_FUNC(Condition, Error, IsFailure)(NULL) == true);
  assert(MODULE_FUNC(Condition, Error, Is)(NULL, STATUS_CONST(SUCCESS)) == false);
  assert(strstr(MODULE_FUNC(Condition, Error, Message)(NULL), "Unknown") != NULL);

  /* 2. Context binding on TError */
  MODULE_TYPE(Diagnostic, Context) ctx = {0};
  assert(MODULE_FUNC(Diagnostic, Context, Init)(&ctx) == STATUS_CONST(SUCCESS));
  int dummyData = 1234;
  assert(MODULE_FUNC(Diagnostic, Context, Create)(&ctx, "test_file.c", 42, "test_func",
                                                  "Sample description", &dummyData) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Condition, Error, HasContext)(&err) == false);
  assert(MODULE_FUNC(Condition, Error, SetContext)(&err, &ctx) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, HasContext)(&err) == true);
  assert(MODULE_FUNC(Condition, Error, Context)(&err)->line == 42);
  assert(strcmp(MODULE_FUNC(Diagnostic, Context, Function)(MODULE_FUNC(Condition, Error, Context)(&err)), "test_func") == 0);

  /* SetOrigin directly */
  assert(MODULE_FUNC(Condition, Error, SetOrigin)(&err, "main.c", 99, "main", "Direct context", NULL) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, HasContext)(&err) == true);
  assert(MODULE_FUNC(Condition, Error, Context)(&err)->line == 99);
  assert(strcmp(MODULE_FUNC(Condition, Error, Context)(&err)->description, "Direct context") == 0);

  /* Clear also clears context */
  MODULE_FUNC(Condition, Error, Clear)(&err);
  assert(MODULE_FUNC(Condition, Error, HasContext)(&err) == false);

  /* 3. Error Chain: cause chaining, depth, root cause, and cycle detection */
  MODULE_TYPE(Condition, Error) err1, err2, err3;
  assert(MODULE_FUNC(Condition, Error, Create)(&err1, STATUS_CONST(NOT_FOUND), "Resource missing") ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, Create)(&err2, STATUS_CONST(GENERIC_ERROR), "Database lookup failed") ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, Create)(&err3, STATUS_CONST(TIMEOUT), "Request timed out") ==
         STATUS_CONST(SUCCESS));

  /* Initial depth of independent errors is 1 */
  assert(MODULE_FUNC(Condition, Error, Depth)(&err1) == 1);
  assert(MODULE_FUNC(Condition, Error, HasCause)(&err1) == false);
  assert(MODULE_FUNC(Condition, Error, Cause)(&err1) == NULL);
  assert(MODULE_FUNC(Condition, Error, RootCause)(&err1) == &err1);

  /* Chain: err3 -> err2 -> err1 */
  assert(MODULE_FUNC(Condition, Error, SetCause)(&err2, &err1) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, HasCause)(&err2) == true);
  assert(MODULE_FUNC(Condition, Error, Cause)(&err2) == &err1);
  assert(MODULE_FUNC(Condition, Error, Depth)(&err2) == 2);
  assert(MODULE_FUNC(Condition, Error, RootCause)(&err2) == &err1);

  assert(MODULE_FUNC(Condition, Error, SetCause)(&err3, &err2) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, HasCause)(&err3) == true);
  assert(MODULE_FUNC(Condition, Error, Cause)(&err3) == &err2);
  assert(MODULE_FUNC(Condition, Error, Depth)(&err3) == 3);
  assert(MODULE_FUNC(Condition, Error, RootCause)(&err3) == &err1);

#if !defined(CONDITION_DISABLE_FUNCTION_TABLE)
  /* Polymorphic invocation of chain methods via OBJECT_CALL */
  assert(OBJECT_CALL_0(&err3, HasCause) == true);
  assert(OBJECT_CALL_0(&err3, Depth) == 3);
  assert(OBJECT_CALL_0(&err3, RootCause) == &err1);
#endif

  /* Direct self-cycle rejection */
  assert(MODULE_FUNC(Condition, Error, SetCause)(&err1, &err1) == STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Condition, Error, HasCause)(&err1) == false);

  /* Indirect cycle rejection: err1 -> err3 would create cycle err3 -> err2 -> err1 -> err3 */
  assert(MODULE_FUNC(Condition, Error, SetCause)(&err1, &err3) == STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Condition, Error, HasCause)(&err1) == false);

  /* Clearing cause by passing NULL */
  assert(MODULE_FUNC(Condition, Error, SetCause)(&err3, NULL) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, HasCause)(&err3) == false);
  assert(MODULE_FUNC(Condition, Error, Depth)(&err3) == 1);

  /* Max depth overflow test (MAX_CHAIN_DEPTH = 16) */
  MODULE_TYPE(Condition, Error) chainErrors[17];
  for (size_t i = 0; i < 16; ++i) {
    assert(MODULE_FUNC(Condition, Error, FromStatus)(&chainErrors[i], STATUS_CONST(GENERIC_ERROR)) ==
           STATUS_CONST(SUCCESS));
    if (i > 0) {
      assert(MODULE_FUNC(Condition, Error, SetCause)(&chainErrors[i], &chainErrors[i - 1]) ==
             STATUS_CONST(SUCCESS));
    }
  }
  assert(MODULE_FUNC(Condition, Error, Depth)(&chainErrors[15]) == 16);

  /* Exceeding MAX_CHAIN_DEPTH */
  assert(MODULE_FUNC(Condition, Error, FromStatus)(&chainErrors[16], STATUS_CONST(GENERIC_ERROR)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, SetCause)(&chainErrors[16], &chainErrors[15]) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_FUNC(Condition, Error, HasCause)(&chainErrors[16]) == false);

  /* 4. Panic and Contract Functions + COSMERON_WHERE / COSMERON_ASSERT */
  assert(strcmp(MODULE_FUNC(Condition, Panic, KindName)(MODULE_CONST(Condition, PANIC)), "PANIC") == 0);
  assert(strcmp(MODULE_FUNC(Condition, Panic, KindName)(MODULE_CONST(Condition, ASSERT)), "ASSERT") == 0);
  assert(strcmp(MODULE_FUNC(Condition, Panic, KindName)(MODULE_CONST(Condition, VERIFY)), "VERIFY") == 0);
  assert(strcmp(MODULE_FUNC(Condition, Panic, KindName)(MODULE_CONST(Condition, ENSURE)), "ENSURE") == 0);
  assert(strcmp(MODULE_FUNC(Condition, Panic, KindName)(MODULE_CONST(Condition, UNREACHABLE)), "UNREACHABLE") == 0);
  assert(strcmp(MODULE_FUNC(Condition, Panic, KindName)((MODULE_ENUM(Condition, PanicKind))999), "UNKNOWN") == 0);
  assert(strcmp(MODULE_FUNC(Condition, Panic, KindMessage)(MODULE_CONST(Condition, ASSERT)),
                "Development assertion failed") == 0);
  assert(strcmp(MODULE_FUNC(Condition, Panic, KindMessage)((MODULE_ENUM(Condition, PanicKind))999),
                "Unknown panic") == 0);

  struct {
    unsigned int flag : 1;
  } bitfieldTest = {1U};
  COSMERON_ASSERT(bitfieldTest.flag);

  TestPanicState panicState = {false, MODULE_CONST(Condition, PANIC), {0}, {0}, 0U};
  MODULE_DELEGATE(Condition, Panic, Handler) panicCb = {
      .function = test_panic_handler,
      .context = &panicState
  };
  MODULE_FUNC(Condition, Panic, SetHandler)(panicCb);

  /* Test Panic_Now */
  MODULE_FUNC(Condition, Panic, Now)("Explicit fatal event", COSMERON_WHERE);
  assert(panicState.triggered == true);
  assert(panicState.lastKind == MODULE_CONST(Condition, PANIC));
  assert(strcmp(panicState.lastMessage, "Explicit fatal event") == 0);
  assert(panicState.lastLine > 0U);

  /* Test COSMERON_ASSERT on failing condition */
  panicState.triggered = false;
  COSMERON_ASSERT(10 == 20);
  assert(panicState.triggered == true);
  assert(panicState.lastKind == MODULE_CONST(Condition, ASSERT));
  assert(strcmp(panicState.lastExpression, "10 == 20") == 0);

  /* Test COSMERON_ASSERT on true condition (must not trigger) */
  panicState.triggered = false;
  COSMERON_ASSERT(10 == 10);
  assert(panicState.triggered == false);

  /* Test Panic_Assert function */
  panicState.triggered = false;
  MODULE_FUNC(Condition, Panic, Assert)(false, "x > 0", COSMERON_WHERE);
  assert(panicState.triggered == true);
  assert(panicState.lastKind == MODULE_CONST(Condition, ASSERT));
  assert(strcmp(panicState.lastExpression, "x > 0") == 0);

  /* Test Panic_Verify function */
  panicState.triggered = false;
  MODULE_FUNC(Condition, Panic, Verify)(5 > 100, "5 > 100", COSMERON_WHERE);
  assert(panicState.triggered == true);
  assert(panicState.lastKind == MODULE_CONST(Condition, VERIFY));
  assert(strcmp(panicState.lastMessage, "5 > 100") == 0);

  /* Test Panic_Ensure function */
  panicState.triggered = false;
  MODULE_FUNC(Condition, Panic, Ensure)(2 + 2 == 5, "2 + 2 == 5", COSMERON_WHERE);
  assert(panicState.triggered == true);
  assert(panicState.lastKind == MODULE_CONST(Condition, ENSURE));

  /* Test Panic_Unreachable function */
  panicState.triggered = false;
  MODULE_FUNC(Condition, Panic, Unreachable)(COSMERON_WHERE);
  assert(panicState.triggered == true);
  assert(panicState.lastKind == MODULE_CONST(Condition, UNREACHABLE));

  /* Reset Panic handler */
  MODULE_FUNC(Condition, Panic, ResetHandler)();

  /* 5. Exception Control Flow (Try, TryScope, ThrowStatus, Rethrow, CurrentError) */
  /* 5.1 TryScope normal execution without throwing */
  {
    ExceptionTestCtx ctx = {0};
    MODULE_TYPE(Condition, Exception_Scope) scope = {
        .tryAction = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
            exc_action_normal, &ctx),
        .onCatch = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Catcher), Bind)(
            exc_catcher_record, &ctx),
        .onFinally = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
            exc_finally_record, &ctx),
    };
    MODULE_TYPE(Condition, Error) caughtErr = {0};
    OPSTATUS st = MODULE_FUNC(Condition, Exception, TryScope)(scope, &caughtErr);
    assert(st == STATUS_CONST(SUCCESS));
    assert(ctx.tryRan == true);
    assert(ctx.catchRan == false);
    assert(ctx.finallyRan == true);
    assert(MODULE_FUNC(Condition, Exception, HasActiveFrame)() == false);
  }

  /* 5.2 Try (compact form) + ThrowStatus */
  {
    ExceptionTestCtx ctx = {
        .shouldThrow = true,
        .statusToThrow = STATUS_CONST(INVALID_ARGUMENT),
        .messageToThrow = "Test exception message",
    };
    MODULE_TYPE(Condition, Error) caughtErr = {0};
    OPSTATUS st = MODULE_FUNC(Condition, Exception, Try)(
        NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
            exc_action_throw, &ctx),
        &caughtErr);
    assert(st == STATUS_CONST(INVALID_ARGUMENT));
    assert(ctx.tryRan == true);
    assert(caughtErr.code == STATUS_CONST(INVALID_ARGUMENT));
    assert(strcmp(caughtErr.message, "Test exception message") == 0);
    assert(MODULE_FUNC(Diagnostic, Context, HasOrigin)(&caughtErr.context) == true);
    assert(MODULE_FUNC(Condition, Exception, HasActiveFrame)() == false);
  }

  /* 5.3 Cleanup callback execution via RegisterCleanup */
  {
    ExceptionTestCtx ctx = {0};
    MODULE_TYPE(Condition, Exception_Scope) scope = {
        .tryAction = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
            exc_action_with_cleanup, &ctx),
        .onCatch = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Catcher), Bind)(
            exc_catcher_record, &ctx),
        .onFinally = DELEGATE_EMPTY,
    };
    OPSTATUS st = MODULE_FUNC(Condition, Exception, TryScope)(scope, NULL);
    assert(st == STATUS_CONST(OUT_OF_MEMORY));
    assert(ctx.tryRan == true);
    assert(ctx.catchRan == true);
    assert(ctx.cleanupRan == true);
  }

  /* 5.4 Nested TryScope and Rethrow */
  {
    ExceptionTestCtx outerCtx = {0};
    ExceptionTestCtx innerCtx = {
        .shouldThrow = true,
        .rethrow = true,
        .statusToThrow = STATUS_CONST(TIMEOUT),
        .messageToThrow = "Nested timeout",
    };
    NestedExceptionCtx nested = {.outer = &outerCtx, .inner = &innerCtx};

    MODULE_TYPE(Condition, Exception_Scope) outerScope = {
        .tryAction = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
            exc_nested_outer_action, &nested),
        .onCatch = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Catcher), Bind)(
            exc_catcher_record, &outerCtx),
        .onFinally = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
            exc_finally_record, &outerCtx),
    };
    MODULE_TYPE(Condition, Error) outerErr = {0};
    OPSTATUS st = MODULE_FUNC(Condition, Exception, TryScope)(outerScope, &outerErr);

    assert(st == STATUS_CONST(TIMEOUT));
    assert(outerErr.code == STATUS_CONST(TIMEOUT));
    assert(strcmp(outerErr.message, "Nested timeout") == 0);
    assert(outerCtx.tryRan == true);
    assert(innerCtx.tryRan == true);
    assert(innerCtx.catchRan == true);
    assert(innerCtx.finallyRan == true);
    assert(outerCtx.catchRan == true);
    assert(outerCtx.finallyRan == true);
    assert(MODULE_FUNC(Condition, Exception, HasActiveFrame)() == false);
  }

  /* 5.5 Throw inside onCatch runs onFinally, propagates to outer, clears CurrentError */
  {
    ExceptionTestCtx inner = {
        .shouldThrow = true,
        .statusToThrow = STATUS_CONST(NOT_FOUND),
        .messageToThrow = "Initial error",
    };
    ExceptionTestCtx outer = {0};
    MODULE_TYPE(Condition, Exception_Scope) outerScope = {
        .tryAction = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
            exc_inner_catch_throws, &inner),
        .onCatch = NS(MODULE_DELEGATE_FUNC(Condition, Exception_Catcher), Bind)(
            exc_catcher_record, &outer),
        .onFinally = DELEGATE_EMPTY,
    };
    MODULE_TYPE(Condition, Error) outErr = {0};
    OPSTATUS st = MODULE_FUNC(Condition, Exception, TryScope)(outerScope, &outErr);
    assert(st == STATUS_CONST(ALREADY_EXISTS));
    assert(strcmp(outErr.message, "Thrown from onCatch") == 0);
    assert(inner.catchRan == true);
    assert(inner.finallyRan == true);
    assert(outer.catchRan == true);
    assert(MODULE_FUNC(Condition, Exception, CurrentError)() == NULL);
    assert(MODULE_FUNC(Condition, Exception, HasActiveFrame)() == false);
  }

  /* 5.6 Throw copies error before cleanup/defer unwind */
  {
    ThrowMutateCtx ctx = {0};
    MODULE_TYPE(Condition, Error) outErr = {0};
    OPSTATUS st = MODULE_FUNC(Condition, Exception, Try)(
        NS(MODULE_DELEGATE_FUNC(Condition, Exception_Action), Bind)(
            exc_action_throw_mutated, &ctx),
        &outErr);
    assert(st == STATUS_CONST(OUT_OF_RANGE));
    assert(ctx.mutatedInCleanup == true);
    assert(outErr.code == STATUS_CONST(OUT_OF_RANGE));
    assert(strcmp(outErr.message, "Original error") == 0);
  }

  return 0;
}
