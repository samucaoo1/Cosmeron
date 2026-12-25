#pragma once

#include "Common.inc"
#include "../../Chrono/Clock/Clock.h"

/* ========================================================================== */
/* Shared Internal Timestamp Helper (requires Chrono/Clock)                   */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Encoding,
    INTERNAL_EX(Time,
        FUNCTION_INLINE(OPSTATUS, NowUnixMs, (uint64_t *outUnixMs), {
          MODULE_TYPE(Chrono, Instant) now;
          OPSTATUS st = MODULE_FUNC(Chrono, Clock, Instant_Now)(&now);
          if (st != STATUS_CONST(SUCCESS)) {
            return st;
          }
          if (now.seconds < 0) {
            return STATUS_CONST(OUT_OF_RANGE);
          }
          uint64_t ms = ((uint64_t)now.seconds * UINT64_C(1000)) +
                        ((uint64_t)now.nanoseconds / UINT64_C(1000000));
          if (ms > UINT64_C(0xFFFFFFFFFFFF)) {
            return STATUS_CONST(ARITHMETIC_OVERFLOW);
          }
          *outUnixMs = ms;
          return STATUS_CONST(SUCCESS);
        })
    )
));

/* EOF */
