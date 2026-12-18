#include "../../Cosmeron/Modules/Input/Input.h"

#include <stdio.h>

static void OnKeyPressed(MODULE_ENUM(Input, Key) key,
                         MODULE_ENUM(Input, Key) physicalKey, bool repeat,
                         void *userData) {
  (void)physicalKey;
  (void)repeat;
  size_t *count = (size_t *)userData;
  ++(*count);
  printf("KeyPressed event: key=%d\n", (int)key);
}

int main(void) {
  MODULE_TYPE(Input, Context) ctx = {0};
  MODULE_TYPE(Input, ActionMap) map = {0};

  if (MODULE_CALL(Input, Context, Create,
                  (&ctx, MODULE_CONST(Input, CaptureMode, APPLICATION))) !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }

  enum { ACTION_JUMP = 0, AXIS_MOVE_X = 0 };
  MODULE_CALL(Input, ActionMap, Reset, (&map));
  MODULE_CALL(Input, ActionMap, BindKey,
              (&map, ACTION_JUMP, MODULE_CONST(Input, Key, SPACE)));
  MODULE_CALL(Input, ActionMap, BindAxisKeys,
              (&map, AXIS_MOVE_X, MODULE_CONST(Input, Key, A),
               MODULE_CONST(Input, Key, D), 1.0f));

  MODULE_TYPE(Input, Keyboard) *kb =
      MODULE_CALL(Input, Context, Keyboard, (&ctx));
  MODULE_TYPE(Input, Mouse) *mouse = MODULE_CALL(Input, Context, Mouse, (&ctx));

  size_t keyEvents = 0U;
  MODULE_CALL(Input, Keyboard, KeyPressed_Subscribe,
              (kb, DELEGATE_FUNC(Input_Keyboard_KeyPressed_Bind)(
                       OnKeyPressed, &keyEvents)));

  /* Submit synthetic host events */
  MODULE_TYPE(Input, Event) jumpEv = {0};
  jumpEv.type = MODULE_CONST(Input, EventType, KEY_PRESS);
  jumpEv.data.key = MODULE_CONST(Input, Key, SPACE);
  jumpEv.physicalKey = MODULE_CONST(Input, Key, SPACE);

  MODULE_TYPE(Input, Event) moveEv = {0};
  moveEv.type = MODULE_CONST(Input, EventType, KEY_PRESS);
  moveEv.data.key = MODULE_CONST(Input, Key, D);
  moveEv.physicalKey = MODULE_CONST(Input, Key, D);

  MODULE_CALL(Input, Context, Submit, (&ctx, &jumpEv));
  MODULE_CALL(Input, Context, Submit, (&ctx, &moveEv));
  MODULE_CALL(Input, Context, Update, (&ctx));

  printf("Jump pressed: %s | Axis X: %.1f | LastPressed key: %d | Events: %zu\n",
         MODULE_CALL(Input, ActionMap, IsPressed,
                     (&map, ACTION_JUMP, kb, mouse, NULL, NULL))
             ? "yes"
             : "no",
         (double)MODULE_CALL(Input, ActionMap, Axis,
                             (&map, AXIS_MOVE_X, kb, NULL, NULL)),
         (int)MODULE_CALL(Input, Keyboard, LastPressed, (kb)), keyEvents);

  MODULE_CALL(Input, Context, Destroy, (&ctx));
  return 0;
}
