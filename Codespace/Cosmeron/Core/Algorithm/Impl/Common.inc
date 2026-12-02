#pragma once

#include "../../Condition/Status.h"
#include "../../Module/Module.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ========================================================================== */
/* Internal Shared Infrastructure for Algorithm Module                        */
/* ========================================================================== */

#if defined(ALGORITHM_DISABLE_FUNCTION_TABLE) &&                               \
    !defined(COSMERON_DISABLE_FT_Algorithm)
#define COSMERON_DISABLE_FT_Algorithm 1
#endif

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Algorithm,
  INTERNAL(
    OPERATION(CheckedMultiplySize,
              (size_t count, size_t elementSize, size_t *outSize), {
      if (!outSize)
        return STATUS_CONST(INVALID_ARGUMENT);

      if (elementSize != 0U && count > SIZE_MAX / elementSize)
        return STATUS_CONST(ARITHMETIC_OVERFLOW);

      *outSize = count * elementSize;
      return STATUS_CONST(SUCCESS);
    }),

    OPERATION(ValidateDisjointRanges,
              (const void *first, size_t firstSize,
               const void *second, size_t secondSize), {
      uintptr_t firstAddress = (uintptr_t)first;
      uintptr_t secondAddress = (uintptr_t)second;

      if ((uintptr_t)firstSize > (UINTPTR_MAX - firstAddress) ||
          (uintptr_t)secondSize > (UINTPTR_MAX - secondAddress))
        return STATUS_CONST(OUT_OF_RANGE);

      if (firstAddress < secondAddress + secondSize &&
          secondAddress < firstAddress + firstSize)
        return STATUS_CONST(INVALID_ARGUMENT);

      return STATUS_CONST(SUCCESS);
    })
  )
));

/* ========================================================================== *
 * Module Template Forwarding Helper
 * Enables: TEMPLATE_INSTANTIATE(Algorithm, Target, Params...)
 * ========================================================================== */

#ifndef TEMPLATE_Algorithm
#define TEMPLATE_Algorithm(TARGET, ...) NS(TEMPLATE_Algorithm, TARGET)(__VA_ARGS__)
#endif

/* EOF */
