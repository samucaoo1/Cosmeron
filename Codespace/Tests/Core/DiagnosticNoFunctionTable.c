#define DIAGNOSTIC_DISABLE_FUNCTION_TABLE
#define CONDITION_DISABLE_FUNCTION_TABLE

#include "../../Cosmeron/Core/Diagnostic/Context.h"
#include "../../Cosmeron/Core/Diagnostic/Format.h"
#include "../../Cosmeron/Core/Diagnostic/Stacktrace.h"
#include "../../Cosmeron/Core/Condition/Error.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  MODULE_TYPE(Diagnostic, Context) ctx = {0};
  assert(MODULE_FUNC(Diagnostic, Context, Create)(
             &ctx, "noft.c", 12U, "main", "No FT context", NULL) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Diagnostic, Context, HasOrigin)(&ctx) == true);

  MODULE_TYPE(Condition, Error) root = {0};
  MODULE_TYPE(Condition, Error) top = {0};
  assert(MODULE_FUNC(Condition, Error, Create)(
             &root, STATUS_CONST(NOT_FOUND), "Missing item") ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, Create)(
             &top, STATUS_CONST(GENERIC_ERROR), "Top failure") ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, SetContext)(&top, &ctx) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Condition, Error, SetCause)(&top, &root) ==
         STATUS_CONST(SUCCESS));

  char buf[512];
  size_t written = 0U;

  assert(MODULE_FUNC(Diagnostic, Format, Simple)(
             &top, buf, sizeof(buf), &written) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "[GENERIC_ERROR] Top failure") == 0);

  assert(MODULE_FUNC(Diagnostic, Format, Detailed)(
             &top, buf, sizeof(buf), &written) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "[GENERIC_ERROR] Top failure (at noft.c:12 in main() - No FT context)") == 0);

  assert(MODULE_FUNC(Diagnostic, Format, Chain)(
             &top, buf, sizeof(buf), &written) == STATUS_CONST(SUCCESS));
  assert(strstr(buf, "[#0] [GENERIC_ERROR] Top failure") != NULL);
  assert(strstr(buf, "[#1] [NOT_FOUND] Missing item") != NULL);

  assert(MODULE_FUNC(Diagnostic, Format, Context)(
             &ctx, buf, sizeof(buf), &written) == STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "at noft.c:12 in main() - No FT context") == 0);

  MODULE_TYPE(Diagnostic, Stacktrace) st = {0};
  assert(MODULE_FUNC(Diagnostic, Stacktrace, Capture)(&st, 0U, 8U) ==
         STATUS_CONST(SUCCESS));
  size_t count = MODULE_FUNC(Diagnostic, Stacktrace, FrameCount)(&st);
  assert(count > 0U && count <= 8U);

  void *addr = NULL;
  assert(MODULE_FUNC(Diagnostic, Stacktrace, FrameAt)(&st, 0U, &addr) ==
         STATUS_CONST(SUCCESS));
  assert(addr != NULL);

  assert(MODULE_FUNC(Diagnostic, Stacktrace, Format)(
             &st, buf, sizeof(buf), &written) == STATUS_CONST(SUCCESS));
  assert(written > 0U && buf[0] == '#');

  MODULE_FUNC(Diagnostic, Stacktrace, Clear)(&st);
  assert(MODULE_FUNC(Diagnostic, Stacktrace, FrameCount)(&st) == 0U);

  printf("DiagnosticNoFunctionTable tests passed!\n");
  return 0;
}
