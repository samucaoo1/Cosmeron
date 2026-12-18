#pragma once

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(GRAPHICS_DISABLE_FUNCTION_TABLE) &&                                \
    !defined(COSMERON_DISABLE_FT_Graphics)
#define COSMERON_DISABLE_FT_Graphics 1
#endif

#if defined(GRAPHICS_TERMINAL_DISABLE_FUNCTION_TABLE) &&                       \
    !defined(COSMERON_DISABLE_FT_Graphics_Terminal)
#define COSMERON_DISABLE_FT_Graphics_Terminal 1
#endif

#if defined(GRAPHICS_CONSOLE_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Graphics_Console)
#define COSMERON_DISABLE_FT_Graphics_Console 1
#endif

#if defined(GRAPHICS_CANVAS_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Graphics_Canvas)
#define COSMERON_DISABLE_FT_Graphics_Canvas 1
#endif

/* ========================================================================== */
/* Shared Terminal Limits (Row-Tuple Pattern)                                 */
/* ========================================================================== */

#define GRAPHICS_TERMINAL_LIMIT_COL_NAME(NAME, VALUE) NAME
#define GRAPHICS_TERMINAL_LIMIT_COL_VALUE(NAME, VALUE) VALUE
#define GRAPHICS_TERMINAL_LIMIT_GET(FIELD, ROW)                                \
  PP_OP_CAT2(GRAPHICS_TERMINAL_LIMIT_COL_, FIELD) ROW

#define GRAPHICS_TERMINAL_LIMIT_TABLE(X)                                       \
  X((DEFAULT_COLS, 80U))                                                       \
  X((DEFAULT_ROWS, 24U))                                                       \
  X((INPUT_QUEUE_CAPACITY, 256U))                                              \
  X((EVENT_QUEUE_CAPACITY, 64U))                                               \
  X((OUTPUT_INITIAL_CAPACITY, 4096U))                                          \
  X((ESCAPE_TIMEOUT_US, 30000U))                                               \
  X((DSR_TIMEOUT_US, 60000U))

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    ENUM_EX(TerminalLimit, GRAPHICS_TERMINAL_LIMIT_TABLE, QUALIFIED)
));

/* EOF */
