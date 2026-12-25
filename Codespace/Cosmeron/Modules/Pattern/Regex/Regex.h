#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* RegexFlag & RegexErrorKind X-Macro Tables                                  */
/* ========================================================================== */

#define PATTERN_REGEX_FLAG_COL_NAME(NAME, VALUE) NAME
#define PATTERN_REGEX_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define PATTERN_REGEX_FLAG_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(PATTERN_REGEX_FLAG_COL_, FIELD) ROW

#define PATTERN_REGEX_FLAG_TABLE(X)                                            \
  X((NONE, 0U))                                                                \
  X((CASE_INSENSITIVE, (1U << 0)))                                             \
  X((MULTILINE, (1U << 1)))                                                    \
  X((DOT_ALL, (1U << 2)))                                                      \
  X((UNGREEDY, (1U << 3)))                                                     \
  X((LITERAL, (1U << 4)))

#define PATTERN_REGEX_ERROR_KIND_COL_NAME(NAME, VALUE) NAME
#define PATTERN_REGEX_ERROR_KIND_COL_VALUE(NAME, VALUE) VALUE
#define PATTERN_REGEX_ERROR_KIND_GET(FIELD, ROW)                               \
  PP_OP_CAT2(PATTERN_REGEX_ERROR_KIND_COL_, FIELD) ROW

#define PATTERN_REGEX_ERROR_KIND_TABLE(X)                                      \
  X((NONE, 0))                                                                 \
  X((UNCLOSED_GROUP, 1))                                                       \
  X((UNMATCHED_PAREN, 2))                                                      \
  X((UNCLOSED_CLASS, 3))                                                       \
  X((INVALID_RANGE, 4))                                                        \
  X((INVALID_QUANTIFIER, 5))                                                   \
  X((INVALID_ESCAPE, 6))                                                       \
  X((UNSUPPORTED_FEATURE, 7))                                                  \
  X((LIMIT_EXCEEDED, 8))                                                       \
  X((INVALID_FLAG, 9))

#define PATTERN_REGEX_OP_COL_NAME(NAME, VALUE) NAME
#define PATTERN_REGEX_OP_COL_VALUE(NAME, VALUE) VALUE
#define PATTERN_REGEX_OP_GET(FIELD, ROW)                                       \
  PP_OP_CAT2(PATTERN_REGEX_OP_COL_, FIELD) ROW

#define PATTERN_REGEX_OP_TABLE(X)                                              \
  X((MATCH, 0))                                                                \
  X((LITERAL, 1))                                                              \
  X((ANY, 2))                                                                  \
  X((CLASS, 3))                                                                \
  X((SPLIT, 4))                                                                \
  X((JMP, 5))                                                                  \
  X((SAVE, 6))                                                                 \
  X((ASSERT, 7))

#define PATTERN_REGEX_ASSERT_COL_NAME(NAME, VALUE) NAME
#define PATTERN_REGEX_ASSERT_COL_VALUE(NAME, VALUE) VALUE
#define PATTERN_REGEX_ASSERT_GET(FIELD, ROW)                                   \
  PP_OP_CAT2(PATTERN_REGEX_ASSERT_COL_, FIELD) ROW

#define PATTERN_REGEX_ASSERT_TABLE(X)                                          \
  X((START_TEXT, 0))                                                           \
  X((END_TEXT, 1))                                                             \
  X((START_LINE, 2))                                                           \
  X((END_LINE, 3))                                                             \
  X((WORD_BOUNDARY, 4))                                                        \
  X((NON_WORD_BOUNDARY, 5))

/* ========================================================================== */
/* Public POD Types & Internal Bytecode Structures                            */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Pattern,
    ENUM_EX(RegexFlag, PATTERN_REGEX_FLAG_TABLE, QUALIFIED),
    ENUM_EX(RegexErrorKind, PATTERN_REGEX_ERROR_KIND_TABLE, QUALIFIED),
    ENUM_EX(RegexOp, PATTERN_REGEX_OP_TABLE, QUALIFIED),
    ENUM_EX(RegexAssert, PATTERN_REGEX_ASSERT_TABLE, QUALIFIED),

    STRUCT(RegexError,
        FIELDS(
            MODULE_ENUM(Pattern, RegexErrorKind) kind;
            size_t offset;
        )
    ),

    STRUCT(RegexMatch,
        FIELDS(
            MODULE_TYPE(Pattern, Span) full;
            MODULE_TYPE(Pattern, Span) groups[CNS(Pattern, Internal, MAX_CAPTURE_GROUPS)];
            size_t groupCount;
        )
    ),

    ISTRUCT(RegexRange,
        FIELDS(
            MODULE_TYPE(Text, Char32) lo;
            MODULE_TYPE(Text, Char32) hi;
        )
    ),

    ISTRUCT(RegexCharClass,
        FIELDS(
            MODULE_ITYPE(Pattern, RegexRange) *ranges;
            size_t count;
            size_t capacity;
            bool negated;
            bool caseInsensitive;
        )
    ),

    ISTRUCT(RegexInst,
        FIELDS(
            uint8_t opcode;
            uint8_t flags;
            uint16_t aux;
            uint32_t arg1;
            uint32_t arg2;
        )
    ),

    ISTRUCT(RegexProgram,
        FIELDS(
            MODULE_ITYPE(Pattern, RegexInst) *insts;
            size_t instCount;
            size_t instCapacity;
            MODULE_ITYPE(Pattern, RegexCharClass) *classes;
            size_t classCount;
            size_t classCapacity;
            size_t captureCount;
            uint32_t flags;
        )
    )
));

/* ========================================================================== */
/* Streaming Callbacks (Delegates)                                            */
/* ========================================================================== */

COSMERON_PROTECTED(DELEGATE_PREDICATE(
    PatternRegexMatchFn,
    (const MODULE_TYPE(Pattern, RegexMatch) *match)));

COSMERON_PROTECTED(DELEGATE_PREDICATE(
    PatternRegexSplitFn,
    (MODULE_TYPE(Text, View8) piece)));

/* ========================================================================== */
/* Object & Package Declaration: Pattern_Regex                                */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Pattern,
    OBJECT(Regex,
        FIELDS(
            MODULE_ITYPE(Pattern, RegexProgram) *program;
            bool valid;
        ),
        OPERATION(Compile,
                  (MODULE_TYPE(Text, View8) pattern, uint32_t flags,
                   MODULE_TYPE(Pattern, RegexError) *outError)),
        PROCEDURE(Destroy, ()),
        CONST_PREDICATE_INLINE(IsValid, (), {
          return self != NULL && self->valid && self->program != NULL;
        }),
        CONST_FUNCTION(size_t, CaptureCount, ()),
        CONST_PREDICATE(IsMatch, (MODULE_TYPE(Text, View8) text)),
        CONST_PREDICATE(FullMatch, (MODULE_TYPE(Text, View8) text)),
        CONST_OPERATION(Find,
                        (MODULE_TYPE(Text, View8) text,
                         MODULE_TYPE(Pattern, RegexMatch) *outMatch,
                         bool *outFound)),
        CONST_OPERATION(FindFrom,
                        (MODULE_TYPE(Text, View8) text, size_t startOffset,
                         MODULE_TYPE(Pattern, RegexMatch) *outMatch,
                         bool *outFound)),
        CONST_OPERATION(FindAll,
                        (MODULE_TYPE(Text, View8) text,
                         TDELEGATE(PatternRegexMatchFn) callback)),
        CONST_OPERATION(Replace,
                        (MODULE_TYPE(Text, View8) text,
                         MODULE_TYPE(Text, View8) replacement,
                         char *outBuf, size_t capacity, size_t *outSize)),
        CONST_OPERATION(ReplaceAll,
                        (MODULE_TYPE(Text, View8) text,
                         MODULE_TYPE(Text, View8) replacement,
                         char *outBuf, size_t capacity, size_t *outSize)),
        CONST_OPERATION(Split,
                        (MODULE_TYPE(Text, View8) text,
                         TDELEGATE(PatternRegexSplitFn) callback))
    ),

    PACKAGE(RegexUtil,
        OPERATION(MatchOnce,
                  (MODULE_TYPE(Text, View8) pattern,
                   MODULE_TYPE(Text, View8) text,
                   uint32_t flags, bool *outMatched)),
        OPERATION(Escape,
                  (MODULE_TYPE(Text, View8) literal,
                   char *outBuf, size_t capacity, size_t *outSize)),
        FUNCTION(MODULE_TYPE(Text, View8), Slice,
                 (MODULE_TYPE(Text, View8) text,
                  MODULE_TYPE(Pattern, Span) span))
    )
));

#include "Impl/Regex.impl"

/* EOF */
