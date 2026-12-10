#pragma once

#include "../Atomic/Atomic.h"

/* ========================================================================== */
/* Object Declaration: Concurrency_TSpinLock                                  */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    OBJECT(SpinLock,
        FIELDS(
            MODULE_TYPE(Concurrency, AtomicBool) locked;
        ),
        OPERATION(Create, ()),
        OPERATION(Lock, ()),
        OPERATION(TryLock, (bool *outAcquired)),
        OPERATION(Unlock, ()),
        CONST_PREDICATE(IsLocked, ())
    )
));

#include "Impl/SpinLock.impl"

/* EOF */
