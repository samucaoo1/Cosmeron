#include "../../Cosmeron/Modules/Graphics/Graphics.h"
#include "../../Cosmeron/Modules/Graphics/Terminal/InputBridge.h"
#include "../../Cosmeron/Modules/Text/Format/Format.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct TestSinkBuffer {
  char data[8192];
  size_t len;
  size_t calls;
} TestSinkBuffer;

static OPSTATUS TestSinkCallback(const char *data, size_t length,
                                 void *context) {
  TestSinkBuffer *buf = (TestSinkBuffer *)context;
  if (buf->len + length >= sizeof(buf->data)) {
    return STATUS_CONST(INSUFFICIENT_SPACE);
  }
  memcpy(buf->data + buf->len, data, length);
  buf->len += length;
  buf->data[buf->len] = '\0';
  ++buf->calls;
  return STATUS_CONST(SUCCESS);
}

static void ResetSink(TestSinkBuffer *buf) {
  buf->len = 0U;
  buf->calls = 0U;
  buf->data[0] = '\0';
}

static void TestConsoleStandard(void) {
  MODULE_TYPE(Graphics, Terminal) *stdTerm =
      MODULE_CALL(Graphics, Console, Standard, ());
  assert(stdTerm != NULL);
  assert(MODULE_CALL(Graphics, Terminal, IsInitialized, (stdTerm)));

  MODULE_TYPED(Tuple, Dual, UInt16) sz = {0};
  assert(MODULE_CALL(Graphics, Terminal, GetSize, (stdTerm, &sz)) ==
         STATUS_CONST(SUCCESS));
  assert(sz.col > 0U && sz.row > 0U);

  MODULE_TYPE(Graphics, TerminalCapabilities) caps = {0};
  assert(MODULE_CALL(Graphics, Terminal, GetCapabilities, (stdTerm, &caps)) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Console, Restore, ()) == STATUS_CONST(SUCCESS));
}

static void TestStreamIOAndScan(void) {
  FILE *inFile = tmpfile();
  FILE *outFile = tmpfile();
  FILE *errFile = tmpfile();
  assert(inFile && outFile && errFile);

  fputs("hello world\nsecret\n42 bounded\n\xC3\xA9", inFile);
  rewind(inFile);

  MODULE_TYPE(Graphics, Terminal) term = {0};
  assert(MODULE_CALL(Graphics, Terminal, CreateFromStreams,
                     (&term, inFile, outFile, errFile)) ==
         STATUS_CONST(SUCCESS));

  /* Output */
  assert(MODULE_CALL(Graphics, Terminal, Write, (&term, "AB", 2U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, WriteLine, (&term, "CD")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, Print, (&term, "%d", 7)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, PrintLn, (&term, "!")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, PutChar, (&term, 0x00E9U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, Flush, (&term)) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Terminal, WriteErr, (&term, "E1", 2U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, WriteErrLine, (&term, "E2")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, PrintErr, (&term, "%s", "E3")) ==
         STATUS_CONST(SUCCESS));

  rewind(outFile);
  char outBuf[64] = {0};
  size_t n = fread(outBuf, 1U, sizeof(outBuf) - 1U, outFile);
  assert(n > 0U);
  assert(strcmp(outBuf, "ABCD\n7!\n\xC3\xA9") == 0);

  rewind(errFile);
  char errBuf[32] = {0};
  n = fread(errBuf, 1U, sizeof(errBuf) - 1U, errFile);
  assert(n > 0U);
  assert(strcmp(errBuf, "E1E2\nE3") == 0);

  /* Input */
  char line[32] = {0};
  size_t len = 0U;
  assert(MODULE_CALL(Graphics, Terminal, ReadLine,
                     (&term, line, sizeof(line), &len)) ==
         STATUS_CONST(SUCCESS));
  assert(len == 11U && strcmp(line, "hello world") == 0);

  assert(MODULE_CALL(Graphics, Terminal, ReadPassword,
                     (&term, NULL, '*', line, sizeof(line), &len)) ==
         STATUS_CONST(SUCCESS));
  assert(len == 6U && strcmp(line, "secret") == 0);

  int num = 0;
  char word[16] = {0};
  assert(MODULE_CALL(Graphics, Terminal, Scan, (&term, "%d %15s", &num, word)) ==
         STATUS_CONST(SUCCESS));
  assert(num == 42 && strcmp(word, "bounded") == 0);

  /* Unbounded %s and %n must be rejected */
  assert(MODULE_CALL(Graphics, Terminal, Scan, (&term, "%s", word)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Graphics, Terminal, Scan, (&term, "%n", &num)) ==
         STATUS_CONST(INVALID_ARGUMENT));

  /* Skip newline before UTF-8 GetChar */
  uint32_t cp = 0U;
  assert(MODULE_CALL(Graphics, Terminal, GetChar, (&term, &cp)) ==
         STATUS_CONST(SUCCESS));
  if (cp == (uint32_t)'\n') {
    assert(MODULE_CALL(Graphics, Terminal, GetChar, (&term, &cp)) ==
           STATUS_CONST(SUCCESS));
  }
  assert(cp == 0x00E9U);

  assert(MODULE_CALL(Graphics, Terminal, Destroy, (&term)) ==
         STATUS_CONST(SUCCESS));
  fclose(inFile);
  fclose(outFile);
  fclose(errFile);
}

static void TestSinkColorsBatchingAndWriter(void) {
  TestSinkBuffer sink = {0};
  MODULE_DELEGATE(Text, WriterSink) delegate =
      NS_JOIN(MODULE_DELEGATE_FUNC(Text, WriterSink), Bind)(TestSinkCallback,
                                                            &sink);
  MODULE_TYPE(Graphics, TerminalCapabilities) caps = {
      .interactive = true,
      .ansi = true,
      .unicode = true,
      .mouse = true,
      .colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR),
  };

  MODULE_TYPE(Graphics, Terminal) term = {0};
  assert(MODULE_CALL(Graphics, Terminal, CreateWithSink,
                     (&term, delegate, caps)) == STATUS_CONST(SUCCESS));

  /* TrueColor SGR */
  uint32_t fg = MODULE_FUNC(Text, Attribute, Color, RGB)(10U, 20U, 30U);
  uint32_t bg = MODULE_FUNC(Text, Attribute, Color, RGB)(40U, 50U, 60U);
  assert(MODULE_CALL(Graphics, Terminal, Style_SetColor, (&term, fg, bg)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(sink.data, ";38;2;10;20;30;48;2;40;50;60m") != NULL);

  /* ANSI256 degradation */
  ResetSink(&sink);
  assert(MODULE_CALL(Graphics, Terminal, SetColorDepth,
                     (&term, MODULE_CONST(Graphics, TerminalColorDepth,
                                          ANSI256))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, Style_SetColor, (&term, fg, bg)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(sink.data, ";38;5;") != NULL);
  assert(strstr(sink.data, ";48;5;") != NULL);

  /* ANSI16 degradation */
  ResetSink(&sink);
  assert(MODULE_CALL(Graphics, Terminal, SetColorDepth,
                     (&term, MODULE_CONST(Graphics, TerminalColorDepth,
                                          ANSI16))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, Style_SetColor,
                     (&term, MODULE_FUNC(Text, Attribute, Color, RGB)(255U, 0U,
                                                                      0U),
                      MODULE_FUNC(Text, Attribute, Color, RGB)(0U, 0U, 0U))) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(sink.data, ";91;40m") != NULL);

  /* NONE color depth: no color codes, still valid */
  ResetSink(&sink);
  assert(MODULE_CALL(Graphics, Terminal, SetColorDepth,
                     (&term, MODULE_CONST(Graphics, TerminalColorDepth,
                                          NONE))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, Style_SetColor, (&term, fg, bg)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(sink.data, "\x1b[0m") == 0);

  /* Batching + DEC 2026 synchronized output + Text_Format integration */
  ResetSink(&sink);
  assert(MODULE_CALL(Graphics, Terminal, BeginBatch, (&term)) ==
         STATUS_CONST(SUCCESS));
  assert(sink.calls == 0U);
  assert(MODULE_CALL(Graphics, Terminal, Cursor_SetShape,
                     (&term, MODULE_CONST(Graphics, TerminalCursorShape, BAR))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, ClearToEnd, (&term)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, ClearLineToEnd, (&term)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, Scroll, (&term, 2)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, PrintLink,
                     (&term, "https://cosmeron.dev", "Cosmeron")) ==
         STATUS_CONST(SUCCESS));
  {
    MODULE_TYPE(Text, Writer) writer =
        MODULE_CALL(Graphics, Terminal, AsWriter, (&term));
    assert(MODULE_CALL(Text, Format, To, (&writer, " [%d]", 123)) ==
           STATUS_CONST(SUCCESS));
  }
  assert(sink.calls == 0U);
  assert(MODULE_CALL(Graphics, Terminal, EndBatch, (&term)) ==
         STATUS_CONST(SUCCESS));
  assert(sink.calls == 1U);
  assert(strncmp(sink.data, "\x1b[?2026h", 8U) == 0);
  assert(strstr(sink.data, "\x1b[6 q") != NULL);
  assert(strstr(sink.data, "\x1b[0J") != NULL);
  assert(strstr(sink.data, "\x1b[0K") != NULL);
  assert(strstr(sink.data, "\x1b[2S") != NULL);
  assert(strstr(sink.data, "\x1b]8;;https://cosmeron.dev\x1b\\Cosmeron\x1b]8;;\x1b\\") !=
         NULL);
  assert(strstr(sink.data, " [123]") != NULL);
  assert(strstr(sink.data, "\x1b[?2026l") != NULL);

  /* Tracked Cursor_GetPosition fallback */
  MODULE_TYPED(Tuple, Dual, UInt16) pos = {0};
  assert(MODULE_CALL(Graphics, Terminal, Cursor_SetPosition,
                     (&term, (MODULE_TYPED(Tuple, Dual, UInt16)){.x = 5U,
                                                                 .y = 3U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, Cursor_GetPosition, (&term, &pos)) ==
         STATUS_CONST(SUCCESS));
  assert(pos.x == 5U && pos.y == 3U);

  assert(MODULE_CALL(Graphics, Terminal, Destroy, (&term)) ==
         STATUS_CONST(SUCCESS));
}

static void TestPresentGridDiffAndWideChars(void) {
  TestSinkBuffer sink = {0};
  MODULE_DELEGATE(Text, WriterSink) delegate =
      NS_JOIN(MODULE_DELEGATE_FUNC(Text, WriterSink), Bind)(TestSinkCallback,
                                                            &sink);
  MODULE_TYPE(Graphics, TerminalCapabilities) caps = {
      .interactive = true,
      .ansi = true,
      .unicode = true,
      .mouse = false,
      .colorDepth = MODULE_CONST(Graphics, TerminalColorDepth, TRUECOLOR),
  };

  MODULE_TYPE(Graphics, Terminal) term = {0};
  assert(MODULE_CALL(Graphics, Terminal, CreateWithSink,
                     (&term, delegate, caps)) == STATUS_CONST(SUCCESS));

  MODULE_TYPED(Text, Grid, Char32) grid = {0};
  assert(MODULE_FUNC(Text, Grid, Char32, Create)(
             &grid, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 4U, .row = 2U}) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Text, Grid, Char32, Clear)(&grid) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Text, Attribute, Cell) style =
      MODULE_FUNC(Text, Attribute, Default)();
  assert(MODULE_FUNC(Text, Grid, Char32, WriteCell)(
             &grid, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 0U, .row = 0U},
             (MODULE_TYPE(Text, Char32))0x4E2DU, style) ==
         STATUS_CONST(SUCCESS));
  /* Mark continuation cell for wide character */
  MODULE_TYPE(Text, Attribute, Cell) contStyle = style;
  contStyle.flags |= MODULE_NS(Text, Attribute, CODE_UNIT_CONTINUATION);
  assert(MODULE_FUNC(Text, Grid, Char32, WriteCell)(
             &grid, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 1U, .row = 0U},
             (MODULE_TYPE(Text, Char32))' ', contStyle) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Text, Grid, Char32, WriteCell)(
             &grid, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 2U, .row = 0U},
             (MODULE_TYPE(Text, Char32))'A', style) == STATUS_CONST(SUCCESS));

  /* First PresentGrid emits full diff */
  assert(MODULE_CALL(Graphics, Terminal, PresentGrid, (&term, &grid)) ==
         STATUS_CONST(SUCCESS));
  assert(sink.calls == 1U);
  assert(strstr(sink.data, "\xE4\xB8\xAD" "A") != NULL);

  /* Second identical PresentGrid emits ONLY sync wrapper (no cell output) */
  ResetSink(&sink);
  assert(MODULE_CALL(Graphics, Terminal, PresentGrid, (&term, &grid)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(sink.data, "\x1b[?2026h\x1b[?2026l") == 0);

  /* Mutate 1 cell -> emits only that cell */
  ResetSink(&sink);
  assert(MODULE_FUNC(Text, Grid, Char32, WriteCell)(
             &grid, (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 3U, .row = 1U},
             (MODULE_TYPE(Text, Char32))'Z', style) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, PresentGrid, (&term, &grid)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(sink.data, "\x1b[2;4H\x1b[0mZ") != NULL);
  assert(strstr(sink.data, "\xE4\xB8\xAD") == NULL);

  /* Immediate Print marks frontDirty -> next PresentGrid redraws */
  assert(MODULE_CALL(Graphics, Terminal, Print, (&term, "hi")) ==
         STATUS_CONST(SUCCESS));
  ResetSink(&sink);
  assert(MODULE_CALL(Graphics, Terminal, PresentGrid, (&term, &grid)) ==
         STATUS_CONST(SUCCESS));
  assert(strstr(sink.data, "\xE4\xB8\xAD") != NULL);

  (void)MODULE_FUNC(Text, Grid, Char32, Destroy)(&grid);
  assert(MODULE_CALL(Graphics, Terminal, Destroy, (&term)) ==
         STATUS_CONST(SUCCESS));
}

static void TestEventFeedAndParser(void) {
  TestSinkBuffer sink = {0};
  MODULE_DELEGATE(Text, WriterSink) delegate =
      NS_JOIN(MODULE_DELEGATE_FUNC(Text, WriterSink), Bind)(TestSinkCallback,
                                                            &sink);
  MODULE_TYPE(Graphics, TerminalCapabilities) caps = {0};
  MODULE_TYPE(Graphics, Terminal) term = {0};
  assert(MODULE_CALL(Graphics, Terminal, CreateWithSink,
                     (&term, delegate, caps)) == STATUS_CONST(SUCCESS));

  const char seq[] =
      "a"
      "\xC3\xA9"
      "\x1b[A"
      "\x1b[1;5C"
      "\x1bOP"
      "\x1b[24~"
      "\x1b[Z"
      "\x01"
      "\x1b[<0;11;6M"
      "\x1b[<0;11;6m"
      "\x1b[<64;2;3M"
      "\x1b[I"
      "\x1b[O"
      "\x1b[200~"
      "\x1b[201~";

  assert(MODULE_CALL(Graphics, Terminal, Event_Feed,
                     (&term, seq, sizeof(seq) - 1U)) == STATUS_CONST(SUCCESS));

  bool avail = false;
  MODULE_TYPE(Graphics, TerminalEvent) ev = {0};

  assert(MODULE_CALL(Graphics, Terminal, Key_Hit, (&term, &avail)) ==
         STATUS_CONST(SUCCESS));
  assert(avail);

  /* 'a' */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.kind == MODULE_CONST(Graphics, TerminalEventKind, KEY) &&
         ev.key == (uint32_t)'a');

  /* UTF-8 'é' */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.kind == MODULE_CONST(Graphics, TerminalEventKind, KEY) &&
         ev.key == 0x00E9U);

  /* UP */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.kind == MODULE_CONST(Graphics, TerminalEventKind, KEY) &&
         ev.key == MODULE_CONST(Graphics, TerminalKey, UP));

  /* Ctrl+Right */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.kind == MODULE_CONST(Graphics, TerminalEventKind, KEY) &&
         ev.key == MODULE_CONST(Graphics, TerminalKey, RIGHT) &&
         (ev.modifiers & MODULE_CONST(Graphics, TerminalKeyMod, CTRL)) != 0U);

  /* F1 */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.key == MODULE_CONST(Graphics, TerminalKey, F1));

  /* F12 */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.key == MODULE_CONST(Graphics, TerminalKey, F12));

  /* Shift+Tab */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.key == MODULE_CONST(Graphics, TerminalKey, TAB) &&
         (ev.modifiers & MODULE_CONST(Graphics, TerminalKeyMod, SHIFT)) != 0U);

  /* Ctrl+A */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.key == (uint32_t)'a' &&
         (ev.modifiers & MODULE_CONST(Graphics, TerminalKeyMod, CTRL)) != 0U);

  /* SGR Mouse press (0-based 10,5) */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.kind == MODULE_CONST(Graphics, TerminalEventKind, POINTER_BUTTON) &&
         ev.pressed && ev.position.x == 10U && ev.position.y == 5U);

  /* SGR Mouse release */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.kind == MODULE_CONST(Graphics, TerminalEventKind, POINTER_BUTTON) &&
         !ev.pressed);

  /* SGR Mouse scroll up */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.kind == MODULE_CONST(Graphics, TerminalEventKind, SCROLL) &&
         ev.scroll == 1 && ev.position.x == 1U && ev.position.y == 2U);

  /* Focus gained / lost */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.kind == MODULE_CONST(Graphics, TerminalEventKind, FOCUS_GAINED));
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.kind == MODULE_CONST(Graphics, TerminalEventKind, FOCUS_LOST));

  /* Bracketed paste */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.kind == MODULE_CONST(Graphics, TerminalEventKind, PASTE_START));
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
             STATUS_CONST(SUCCESS) &&
         avail);
  assert(ev.kind == MODULE_CONST(Graphics, TerminalEventKind, PASTE_END));

  /* Queue empty */
  assert(MODULE_CALL(Graphics, Terminal, Event_Poll, (&term, &ev, &avail)) ==
         STATUS_CONST(SUCCESS) &&
         !avail);

#if !defined(GRAPHICS_DISABLE_FUNCTION_TABLE) &&                               \
    !defined(GRAPHICS_TERMINAL_DISABLE_FUNCTION_TABLE)
  /* Verify OBJECT_CALL dispatch */
  assert(OBJECT_CALL_0(&term, IsInitialized));
  assert(OBJECT_CALL_0(&term, Flush) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, Event_Feed, (&term, "q", 1U)) ==
         STATUS_CONST(SUCCESS));
  uint32_t gotKey = 0U;
  assert(MODULE_CALL(Graphics, Terminal, Key_Get, (&term, &gotKey)) ==
         STATUS_CONST(SUCCESS));
  assert(gotKey == (uint32_t)'q');
#endif

  assert(MODULE_CALL(Graphics, Terminal, Destroy, (&term)) ==
         STATUS_CONST(SUCCESS));
}

typedef struct TestEventLog {
  size_t eventCount;
  size_t keyCount;
  size_t resizeCount;
  uint32_t lastKey;
  uint8_t lastMods;
  MODULE_TYPED(Tuple, Dual, UInt16) lastSize;
} TestEventLog;

static void OnTestTermEvent(const MODULE_TYPE(Graphics, TerminalEvent) *ev,
                            void *ctx) {
  TestEventLog *log = (TestEventLog *)ctx;
  (void)ev;
  ++log->eventCount;
}

static void OnTestTermKey(uint32_t key, uint8_t modifiers, void *ctx) {
  TestEventLog *log = (TestEventLog *)ctx;
  ++log->keyCount;
  log->lastKey = key;
  log->lastMods = modifiers;
}

static void OnTestTermResize(MODULE_TYPED(Tuple, Dual, UInt16) size,
                               void *ctx) {
  TestEventLog *log = (TestEventLog *)ctx;
  ++log->resizeCount;
  log->lastSize = size;
}

static void TestReactiveEventsAndInputBridge(void) {
  TestSinkBuffer sink = {0};
  MODULE_DELEGATE(Text, WriterSink) delegate =
      NS_JOIN(MODULE_DELEGATE_FUNC(Text, WriterSink), Bind)(TestSinkCallback,
                                                            &sink);
  MODULE_TYPE(Graphics, TerminalCapabilities) caps = {0};
  MODULE_TYPE(Graphics, Terminal) term = {0};
  assert(MODULE_CALL(Graphics, Terminal, CreateWithSink,
                     (&term, delegate, caps)) == STATUS_CONST(SUCCESS));

  /* 1. Reactive events + Event_Dispatch */
  TestEventLog log = {0};
  assert(MODULE_CALL(Graphics, Terminal, OnEvent_Subscribe,
                     (&term, DELEGATE_FUNC(Graphics_Terminal_OnEvent_Bind)(
                                 OnTestTermEvent, &log))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, OnKey_Subscribe,
                     (&term, DELEGATE_FUNC(Graphics_Terminal_OnKey_Bind)(
                                 OnTestTermKey, &log))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, OnResize_Subscribe,
                     (&term, DELEGATE_FUNC(Graphics_Terminal_OnResize_Bind)(
                                 OnTestTermResize, &log))) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Terminal, Event_Feed,
                     (&term, "\x1b[1;5C", 6U)) == STATUS_CONST(SUCCESS));
  {
    MODULE_TYPE(Graphics, TerminalEvent) rEv = {0};
    rEv.kind = MODULE_CONST(Graphics, TerminalEventKind, RESIZE);
    rEv.size = (MODULE_TYPED(Tuple, Dual, UInt16)){.col = 120U, .row = 40U};
    assert(MODULE_IFUNC(Graphics, Terminal, EvPush)(&term, rEv));
  }
  assert(MODULE_CALL(Graphics, Terminal, Event_Dispatch, (&term)) ==
         STATUS_CONST(SUCCESS));
  assert(log.eventCount == 2U);
  assert(log.keyCount == 1U);
  assert(log.lastKey == MODULE_CONST(Graphics, TerminalKey, RIGHT));
  assert((log.lastMods & MODULE_CONST(Graphics, TerminalKeyMod, CTRL)) != 0U);
  assert(log.resizeCount == 1U);
  assert(log.lastSize.col == 120U && log.lastSize.row == 40U);

  assert(MODULE_CALL(Graphics, Terminal, OnEvent_Unsubscribe,
                     (&term, DELEGATE_FUNC(Graphics_Terminal_OnEvent_Bind)(
                                 OnTestTermEvent, &log))) ==
         STATUS_CONST(SUCCESS));

  /* 2. Opt-in resize signal toggle */
  assert(MODULE_CALL(Graphics, Terminal, Event_EnableResizeSignal,
                     (&term, true)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Terminal, Event_EnableResizeSignal,
                     (&term, false)) == STATUS_CONST(SUCCESS));

  /* 3. TerminalInputBridge -> Input_EventQueue */
  MODULE_TYPE(Input, EventQueue) queue = {0};
  MODULE_CALL(Input, EventQueue, Reset, (&queue));

  const char bridgeSeq[] =
      "a"
      "\x1b[1;5C"
      "\x1b[<0;5;3M"
      "\x1b[<64;1;1M"
      "\x1b[I";
  assert(MODULE_CALL(Graphics, Terminal, Event_Feed,
                     (&term, bridgeSeq, sizeof(bridgeSeq) - 1U)) ==
         STATUS_CONST(SUCCESS));

  size_t forwarded = 0U;
  assert(MODULE_CALL(Graphics, TerminalInputBridge, DrainToQueue,
                     (&term, &queue, &forwarded)) == STATUS_CONST(SUCCESS));
  assert(forwarded == 5U);

  MODULE_TYPE(Input, Event) inEv = {0};
  /* 'a' produces KEY_PRESS(A) + TEXT_INPUT("a") */
  assert(MODULE_CALL(Input, EventQueue, Poll, (&queue, &inEv)));
  assert(inEv.type == MODULE_CONST(Input, EventType, KEY_PRESS) &&
         inEv.data.key == MODULE_CONST(Input, Key, A));
  assert(MODULE_CALL(Input, EventQueue, Poll, (&queue, &inEv)));
  assert(inEv.type == MODULE_CONST(Input, EventType, TEXT_INPUT) &&
         strcmp(inEv.data.text.utf8, "a") == 0);

  /* Ctrl+Right produces KEY_PRESS(RIGHT) with CONTROL modifier */
  assert(MODULE_CALL(Input, EventQueue, Poll, (&queue, &inEv)));
  assert(inEv.type == MODULE_CONST(Input, EventType, KEY_PRESS) &&
         inEv.data.key == MODULE_CONST(Input, Key, RIGHT) &&
         (inEv.modifiers & MODULE_CONST(Input, Modifier, CONTROL)) != 0U);

  /* Mouse press */
  assert(MODULE_CALL(Input, EventQueue, Poll, (&queue, &inEv)));
  assert(inEv.type == MODULE_CONST(Input, EventType, MOUSE_BUTTON_PRESS) &&
         inEv.data.mouseButton == MODULE_CONST(Input, MouseButton, LEFT));

  /* Mouse scroll */
  assert(MODULE_CALL(Input, EventQueue, Poll, (&queue, &inEv)));
  assert(inEv.type == MODULE_CONST(Input, EventType, MOUSE_SCROLL) &&
         inEv.data.motion.y == 1.0f);

  /* Focus gained */
  assert(MODULE_CALL(Input, EventQueue, Poll, (&queue, &inEv)));
  assert(inEv.type == MODULE_CONST(Input, EventType, FOCUS_GAINED));

  assert(!MODULE_CALL(Input, EventQueue, Poll, (&queue, &inEv)));
  assert(MODULE_CALL(Graphics, Terminal, Destroy, (&term)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  TestConsoleStandard();
  TestStreamIOAndScan();
  TestSinkColorsBatchingAndWriter();
  TestPresentGridDiffAndWideChars();
  TestEventFeedAndParser();
  TestReactiveEventsAndInputBridge();
  printf("Graphics/Terminal tests passed!\n");
  return 0;
}
