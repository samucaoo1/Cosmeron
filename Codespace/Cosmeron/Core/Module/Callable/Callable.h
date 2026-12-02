#pragma once

#include "../Namespace.h"
#include "../Common/Tuple.impl"

#include <stdbool.h>
#include <stddef.h>

#define COSMERON_TCALLABLE(NAME) LIB_PREFIX(NS_JOIN(TCallable, NAME))
#define COSMERON_CALLABLE_FUNC(NAME) LIB_PREFIX(NS_JOIN(Callable, NAME))
#define COSMERON_CALLABLE_EMPTY NULL

#define TCALLABLE(NAME) COSMERON_TCALLABLE(NAME)
#define CALLABLE_FUNC(NAME) COSMERON_CALLABLE_FUNC(NAME)
#define CALLABLE_EMPTY COSMERON_CALLABLE_EMPTY

#include "Impl/Callable.impl"
/* EOF */
