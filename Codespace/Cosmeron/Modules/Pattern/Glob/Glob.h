#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* GlobFlag X-Macro Table                                                     */
/* ========================================================================== */

#define PATTERN_GLOB_FLAG_COL_NAME(NAME, VALUE) NAME
#define PATTERN_GLOB_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define PATTERN_GLOB_FLAG_GET(FIELD, ROW)                                      \
  PP_OP_CAT2(PATTERN_GLOB_FLAG_COL_, FIELD) ROW

#define PATTERN_GLOB_FLAG_TABLE(X)                                             \
  X((NONE, 0U))                                                                \
  X((CASE_INSENSITIVE, (1U << 0)))                                             \
  X((PATH_MODE, (1U << 1)))                                                    \
  X((DOT_FILES, (1U << 2)))                                                    \
  X((NO_ESCAPE, (1U << 3)))                                                    \
  X((BRACE_EXPAND, (1U << 4)))

/* ========================================================================== */
/* Package Declaration: Pattern_Glob                                          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Pattern,
    ENUM_EX(GlobFlag, PATTERN_GLOB_FLAG_TABLE, QUALIFIED),

    PACKAGE(Glob,
        PREDICATE(Match,
                  (MODULE_TYPE(Text, View8) pattern,
                   MODULE_TYPE(Text, View8) text)),
        PREDICATE(MatchEx,
                  (MODULE_TYPE(Text, View8) pattern,
                   MODULE_TYPE(Text, View8) text,
                   uint32_t flags)),
        PREDICATE(MatchPath,
                  (MODULE_TYPE(Text, View8) pattern,
                   MODULE_TYPE(Text, View8) path)),
        PREDICATE(MatchCString,
                  (const char *pattern, const char *text, uint32_t flags)),
        PREDICATE(HasMeta, (MODULE_TYPE(Text, View8) pattern)),
        OPERATION(Validate,
                  (MODULE_TYPE(Text, View8) pattern, uint32_t flags)),
        OPERATION(Escape,
                  (MODULE_TYPE(Text, View8) literal,
                   char *outBuf, size_t capacity, size_t *outSize))
    )
));

#include "Impl/Glob.impl"

/* EOF */
