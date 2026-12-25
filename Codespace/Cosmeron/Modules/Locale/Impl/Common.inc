#pragma once

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(LOCALE_DISABLE_FUNCTION_TABLE) &&                                  \
    !defined(COSMERON_DISABLE_FT_Locale)
#define COSMERON_DISABLE_FT_Locale 1
#endif
#if defined(LOCALE_LANGUAGE_TAG_DISABLE_FUNCTION_TABLE) &&                     \
    !defined(COSMERON_DISABLE_FT_Locale_LanguageTag)
#define COSMERON_DISABLE_FT_Locale_LanguageTag 1
#endif
#if defined(LOCALE_PLURAL_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Locale_Plural)
#define COSMERON_DISABLE_FT_Locale_Plural 1
#endif
#if defined(LOCALE_FORMAT_DISABLE_FUNCTION_TABLE) &&                           \
    !defined(COSMERON_DISABLE_FT_Locale_Format)
#define COSMERON_DISABLE_FT_Locale_Format 1
#endif
#if defined(LOCALE_CATALOG_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Locale_Catalog)
#define COSMERON_DISABLE_FT_Locale_Catalog 1
#endif

/* ========================================================================== */
/* Internal Constants Table (Row-Tuple Pattern)                               */
/* ========================================================================== */

#define LOCALE_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define LOCALE_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define LOCALE_INTERNAL_CONST_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(LOCALE_INTERNAL_CONST_COL_, FIELD) ROW

#define LOCALE_INTERNAL_CONST_TABLE(X)                                         \
  X((LANGUAGE_MAX, 9))                                                         \
  X((SCRIPT_MAX, 5))                                                           \
  X((REGION_MAX, 5))                                                           \
  X((CURRENCY_MAX, 8))                                                         \
  X((PLURAL_FORM_COUNT, 6))                                                    \
  X((DEFAULT_CATALOG_CAP, 32))

/* ========================================================================== */
/* Shared Internal Helpers                                                    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Locale,
    INTERNAL(
        ENUM(Const, LOCALE_INTERNAL_CONST_TABLE),

        FUNCTION_INLINE(OPSTATUS, AllocBytes, (void **outPtr, size_t size), {
          *outPtr = NULL;
          return MODULE_FUNC(Memory, Alloc, Bytes)(outPtr, size);
        }),

        PROCEDURE_INLINE(FreeBytes, (void *ptr), {
          if (ptr != NULL) {
            void *p = ptr;
            (void)MODULE_FUNC(Memory, Alloc, Free)(&p);
          }
        }),

        FUNCTION_INLINE(char *, DupStrN, (const char *s, size_t len), {
          void *mem = NULL;
          if (MODULE_IFUNC(Locale, AllocBytes)(&mem, len + 1U) !=
                  STATUS_CONST(SUCCESS) ||
              mem == NULL) {
            return NULL;
          }
          if (len > 0U && s != NULL) {
            memcpy(mem, s, len);
          }
          ((char *)mem)[len] = '\0';
          return (char *)mem;
        }),

        FUNCTION_INLINE(char *, DupCStr, (const char *s), {
          if (s == NULL) return NULL;
          return MODULE_IFUNC(Locale, DupStrN)(s, strlen(s));
        }),

        FUNCTION_INLINE(char, ToLowerAscii, (char c), {
          return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
        }),

        FUNCTION_INLINE(char, ToUpperAscii, (char c), {
          return (c >= 'a' && c <= 'z') ? (char)(c - ('a' - 'A')) : c;
        }),

        FUNCTION_INLINE(bool, IsAlphaAscii, (char c), {
          return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        }),

        FUNCTION_INLINE(bool, IsDigitAscii, (char c), {
          return (c >= '0' && c <= '9');
        }),

        FUNCTION_INLINE(bool, LangIs, (const char *lang, const char *code), {
          return lang != NULL && code != NULL && strcmp(lang, code) == 0;
        }),

        FUNCTION_INLINE(OPSTATUS, AppendBytes,
                        (char *dst, size_t cap, size_t *pos, const char *src,
                         size_t len), {
          if (len > cap - *pos) {
            return STATUS_CONST(INSUFFICIENT_SPACE);
          }
          if (len > 0U) {
            memcpy(dst + *pos, src, len);
            *pos += len;
          }
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(OPSTATUS, AppendStr,
                        (char *dst, size_t cap, size_t *pos, const char *s), {
          if (s == NULL) return STATUS_CONST(SUCCESS);
          return MODULE_IFUNC(Locale, AppendBytes)(dst, cap, pos, s, strlen(s));
        }),

        FUNCTION_INLINE(OPSTATUS, AppendChar,
                        (char *dst, size_t cap, size_t *pos, char c), {
          return MODULE_IFUNC(Locale, AppendBytes)(dst, cap, pos, &c, 1U);
        })
    )
));

/* EOF */
