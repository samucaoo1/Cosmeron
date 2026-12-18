#pragma once

#include "../Impl/Common.inc"
#include "Impl/KeyTable.inc"
#include "Impl/PhysicalTable.inc"

/* ========================================================================== */
/* Modifier X-Macro Table (Row-Tuple Pattern)                                 */
/* ========================================================================== */

#define INPUT_MODIFIER_COL_NAME(NAME, VALUE) NAME
#define INPUT_MODIFIER_COL_VALUE(NAME, VALUE) VALUE
#define INPUT_MODIFIER_GET(FIELD, ROW) PP_OP_CAT2(INPUT_MODIFIER_COL_, FIELD) ROW

#define INPUT_MODIFIER_TABLE(FN)                                               \
  FN((NONE, 0U))                                                               \
  FN((SHIFT, (1U << 0)))                                                       \
  FN((CONTROL, (1U << 1)))                                                     \
  FN((ALT, (1U << 2)))                                                         \
  FN((SUPER, (1U << 3)))

/* ========================================================================== */
/* Declarative Enums: Input_Key & Input_Modifier                              */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Input,
    ENUM_EX(Key, INPUT_KEY_ENUM_TABLE, QUALIFIED_NAME),
    ENUM_EX(Modifier, INPUT_MODIFIER_TABLE, QUALIFIED)
));

/* EOF */
