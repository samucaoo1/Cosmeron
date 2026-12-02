#pragma once

#include "../Namespace.h"
#include "../Common/Tuple.impl"
#include "../Callable/Callable.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define COSMERON_TDELEGATE(NAME) LIB_PREFIX(NS_JOIN(TDelegate, NAME))
#define COSMERON_DELEGATE_FUNC(NAME) LIB_PREFIX(NS_JOIN(Delegate, NAME))

#define TDELEGATE(NAME) COSMERON_TDELEGATE(NAME)
#define DELEGATE_FUNC(NAME) COSMERON_DELEGATE_FUNC(NAME)

#include "Impl/Delegate.impl"
/* EOF */
