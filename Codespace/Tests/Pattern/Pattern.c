#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/Pattern/Pattern.h"
#include "../../Cosmeron/Modules/Test/Test.h"

#include <stdio.h>
#include <string.h>
#if !OS_WINDOWS && !OS_WASI
#include <unistd.h>
#endif

static MODULE_TYPE(Text, View8) V(const char *s) {
  return MODULE_FUNC(Text, View8, FromCStr)(s);
}

/* ========================================================================== */
/* Glob Tests                                                                 */
/* ========================================================================== */

static void CaseGlobBasic(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("*.c"), V("main.c")));
  TEST_EXPECT_FALSE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("*.c"), V("main.h")));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("foo?bar"), V("fooXbar")));
  TEST_EXPECT_FALSE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("foo?bar"), V("foobar")));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("caf?"), V("caf\xC3\xA9")));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("a[bc]d"), V("abd")));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("a[0-9]b"), V("a7b")));
  TEST_EXPECT_FALSE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("a[!0-9]b"), V("a7b")));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("a[!0-9]b"), V("axb")));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("a[^a-z]b"), V("a5b")));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("[]a]"), V("]")));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("\\*.c"), V("*.c")));
  TEST_EXPECT_FALSE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("\\*.c"), V("a.c")));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V(""), V("")));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Glob, Match)(V("*"), V("")));
  TEST_EXPECT_TRUE(
      ctx,
      MODULE_FUNC(Pattern, Glob, MatchEx)(
          V("*.C"), V("main.c"),
          (uint32_t)CNS(Pattern, GlobFlag, CASE_INSENSITIVE)));
  TEST_EXPECT_TRUE(
      ctx,
      MODULE_FUNC(Pattern, Glob, MatchCString)(
          "a\\*b", "a\\*b", (uint32_t)CNS(Pattern, GlobFlag, NO_ESCAPE)));
}

static void CaseGlobPathAndBraces(MODULE_TYPE(Test, Context) *ctx,
                                  void *context) {
  (void)context;
  TEST_EXPECT_FALSE(
      ctx, MODULE_FUNC(Pattern, Glob, MatchPath)(V("*.c"), V("src/main.c")));
  TEST_EXPECT_TRUE(
      ctx, MODULE_FUNC(Pattern, Glob, MatchPath)(V("**/*.c"), V("main.c")));
  TEST_EXPECT_TRUE(
      ctx, MODULE_FUNC(Pattern, Glob, MatchPath)(V("**/*.c"), V("a/b/main.c")));
  TEST_EXPECT_TRUE(
      ctx, MODULE_FUNC(Pattern, Glob, MatchPath)(V("a/**/b"), V("a/b")));
  TEST_EXPECT_TRUE(
      ctx, MODULE_FUNC(Pattern, Glob, MatchPath)(V("a/**/b"), V("a/x/y/b")));
  TEST_EXPECT_TRUE(
      ctx, MODULE_FUNC(Pattern, Glob, MatchPath)(V("src/**"), V("src/a/b.c")));

  /* DOT_FILES gating */
  TEST_EXPECT_FALSE(
      ctx, MODULE_FUNC(Pattern, Glob, MatchPath)(V("*.txt"), V(".hidden.txt")));
  TEST_EXPECT_FALSE(
      ctx, MODULE_FUNC(Pattern, Glob, MatchPath)(V("**/*.c"), V(".git/a.c")));
  TEST_EXPECT_TRUE(
      ctx, MODULE_FUNC(Pattern, Glob, MatchPath)(V(".*.txt"), V(".hidden.txt")));
  TEST_EXPECT_TRUE(
      ctx,
      MODULE_FUNC(Pattern, Glob, MatchEx)(
          V("**/*.c"), V(".git/a.c"),
          (uint32_t)CNS(Pattern, GlobFlag, PATH_MODE) |
              (uint32_t)CNS(Pattern, GlobFlag, DOT_FILES)));

  /* Brace expansion */
  uint32_t braceFlags = (uint32_t)CNS(Pattern, GlobFlag, PATH_MODE) |
                        (uint32_t)CNS(Pattern, GlobFlag, BRACE_EXPAND);
  TEST_EXPECT_TRUE(
      ctx, MODULE_FUNC(Pattern, Glob, MatchEx)(V("src/**/*.{c,h,impl}"),
                                               V("src/a/foo.h"), braceFlags));
  TEST_EXPECT_TRUE(
      ctx, MODULE_FUNC(Pattern, Glob, MatchEx)(V("src/**/*.{c,h,impl}"),
                                               V("src/a/b/bar.impl"),
                                               braceFlags));
  TEST_EXPECT_FALSE(
      ctx, MODULE_FUNC(Pattern, Glob, MatchEx)(V("src/**/*.{c,h,impl}"),
                                               V("src/a/foo.py"), braceFlags));
}

static void CaseGlobMetaValidateEscape(MODULE_TYPE(Test, Context) *ctx,
                                       void *context) {
  (void)context;
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Glob, HasMeta)(V("*.c")));
  TEST_EXPECT_FALSE(ctx, MODULE_FUNC(Pattern, Glob, HasMeta)(V("main.c")));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Glob, Validate)(
               V("src/**/*.{c,h}"),
               (uint32_t)CNS(Pattern, GlobFlag, BRACE_EXPAND)));
  TEST_EXPECT_STATUS_EQ(
      ctx,
      MODULE_FUNC(Pattern, Glob, Validate)(
          V("[abc"), (uint32_t)CNS(Pattern, GlobFlag, NONE)),
      STATUS_CONST(INCOMPLETE_SEQUENCE));
  TEST_EXPECT_STATUS_EQ(
      ctx,
      MODULE_FUNC(Pattern, Glob, Validate)(
          V("abc\\"), (uint32_t)CNS(Pattern, GlobFlag, NONE)),
      STATUS_CONST(INVALID_SEQUENCE));
  TEST_EXPECT_STATUS_EQ(
      ctx,
      MODULE_FUNC(Pattern, Glob, Validate)(
          V("{a,b"), (uint32_t)CNS(Pattern, GlobFlag, BRACE_EXPAND)),
      STATUS_CONST(INCOMPLETE_SEQUENCE));

  char buf[64];
  size_t outLen = 0U;
  MODULE_TYPE(Text, View8) lit = V("a*b?c[0]{x}");
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Glob, Escape)(lit, buf, sizeof(buf), &outLen));
  TEST_EXPECT_TRUE(
      ctx, MODULE_FUNC(Pattern, Glob, Match)(
               MODULE_FUNC(Text, View8, Create)(buf, outLen), lit));

  /* Adversarial linear-time glob */
  TEST_EXPECT_FALSE(
      ctx, MODULE_FUNC(Pattern, Glob, Match)(
               V("*a*a*a*a*a*a*a*a*a*b"),
               V("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa")));
}

/* ========================================================================== */
/* Regex Tests                                                                */
/* ========================================================================== */

static bool OnFindAllCollect(const MODULE_TYPE(Pattern, RegexMatch) *match,
                             void *context) {
  size_t *count = (size_t *)context;
  (void)match;
  (*count)++;
  return true;
}

typedef struct {
  size_t count;
  char pieces[8][32];
} SplitCollector;

static bool OnSplitCollect(MODULE_TYPE(Text, View8) piece, void *context) {
  SplitCollector *col = (SplitCollector *)context;
  if (col->count < 8U) {
    size_t n = piece.size < 31U ? piece.size : 31U;
    if (n > 0U && piece.data != NULL) {
      memcpy(col->pieces[col->count], piece.data, n);
    }
    col->pieces[col->count][n] = '\0';
  }
  col->count++;
  return true;
}

static void CaseRegexBasicAndCaptures(MODULE_TYPE(Test, Context) *ctx,
                                      void *context) {
  (void)context;
  MODULE_TYPE(Pattern, Regex) re;
  memset(&re, 0, sizeof(re));
  MODULE_TYPE(Pattern, RegexError) err;

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, Compile)(&re,
               V("([0-9]{4})-([0-9]{2})-([0-9]{2})"), 0U, &err));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Regex, IsValid)(&re));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Pattern, Regex, CaptureCount)(&re), 4U);

  MODULE_TYPE(Text, View8) text = V("date: 2026-12-25 today");
  MODULE_TYPE(Pattern, RegexMatch) match;
  bool found = false;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, Find)(&re, text, &match, &found));
  TEST_EXPECT_TRUE(ctx, found);
  TEST_EXPECT_VIEW8_EQ(
      ctx, MODULE_FUNC(Pattern, RegexUtil, Slice)(text, match.full), V("2026-12-25"));
  TEST_EXPECT_VIEW8_EQ(
      ctx, MODULE_FUNC(Pattern, RegexUtil, Slice)(text, match.groups[1]), V("2026"));
  TEST_EXPECT_VIEW8_EQ(
      ctx, MODULE_FUNC(Pattern, RegexUtil, Slice)(text, match.groups[2]), V("12"));
  TEST_EXPECT_VIEW8_EQ(
      ctx, MODULE_FUNC(Pattern, RegexUtil, Slice)(text, match.groups[3]), V("25"));

  TEST_EXPECT_FALSE(ctx, MODULE_FUNC(Pattern, Regex, FullMatch)(&re, text));
  TEST_EXPECT_TRUE(
      ctx, MODULE_FUNC(Pattern, Regex, FullMatch)(&re, V("2026-12-25")));

  /* Replace with capture back-references */
  char outBuf[128];
  size_t outLen = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, Replace)(
               &re, text, V("$3/$2/$1 $$"), outBuf, sizeof(outBuf), &outLen));
  TEST_EXPECT_VIEW8_EQ(
      ctx, MODULE_FUNC(Text, View8, Create)(outBuf, outLen),
      V("date: 25/12/2026 $ today"));

  MODULE_FUNC(Pattern, Regex, Destroy)(&re);
  TEST_EXPECT_FALSE(ctx, MODULE_FUNC(Pattern, Regex, IsValid)(&re));
}

static void CaseRegexFeaturesAndUtf8(MODULE_TYPE(Test, Context) *ctx,
                                     void *context) {
  (void)context;
  MODULE_TYPE(Pattern, Regex) re;
  memset(&re, 0, sizeof(re));
  MODULE_TYPE(Pattern, RegexError) err;

  /* Alternation, inline case-insensitive flag, non-capturing group */
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, Compile)(&re, V("(?i)(?:foo|bar)+"), 0U, &err));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Pattern, Regex, FullMatch)(&re, V("FoObAr")));
  TEST_EXPECT_FALSE(ctx, MODULE_FUNC(Pattern, Regex, FullMatch)(&re, V("baz")));
  MODULE_FUNC(Pattern, Regex, Destroy)(&re);

  /* Lazy vs greedy quantifier */
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, Compile)(&re, V("<.*?>"), 0U, &err));
  MODULE_TYPE(Text, View8) html = V("<b>hi</b>");
  MODULE_TYPE(Pattern, RegexMatch) m;
  bool found = false;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, Find)(&re, html, &m, &found));
  TEST_EXPECT_TRUE(ctx, found);
  TEST_EXPECT_VIEW8_EQ(
      ctx, MODULE_FUNC(Pattern, RegexUtil, Slice)(html, m.full), V("<b>"));
  MODULE_FUNC(Pattern, Regex, Destroy)(&re);

  /* FindAll & ReplaceAll */
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, Compile)(&re, V("\\d+"), 0U, &err));
  size_t count = 0U;
  TDELEGATE(PatternRegexMatchFn) findCb =
      DELEGATE_FUNC(PatternRegexMatchFn_Bind)(OnFindAllCollect, &count);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, FindAll)(&re, V("a1 b22 c333"), findCb));
  TEST_EXPECT_EQ_U64(ctx, count, 3U);

  char rbuf[64];
  size_t rlen = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, ReplaceAll)(
               &re, V("a1 b22 c333"), V("#"), rbuf, sizeof(rbuf), &rlen));
  TEST_EXPECT_VIEW8_EQ(
      ctx, MODULE_FUNC(Text, View8, Create)(rbuf, rlen), V("a# b# c#"));
  MODULE_FUNC(Pattern, Regex, Destroy)(&re);

  /* Split */
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, Compile)(&re, V("\\s*,\\s*"), 0U, &err));
  SplitCollector sc;
  memset(&sc, 0, sizeof(sc));
  TDELEGATE(PatternRegexSplitFn) splitCb =
      DELEGATE_FUNC(PatternRegexSplitFn_Bind)(OnSplitCollect, &sc);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, Split)(&re, V("one, two ,  three"), splitCb));
  TEST_EXPECT_EQ_U64(ctx, sc.count, 3U);
  TEST_EXPECT_STR_EQ(ctx, sc.pieces[0], "one");
  TEST_EXPECT_STR_EQ(ctx, sc.pieces[1], "two");
  TEST_EXPECT_STR_EQ(ctx, sc.pieces[2], "three");
  MODULE_FUNC(Pattern, Regex, Destroy)(&re);

  /* POSIX class */
  bool matched = false;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, RegexUtil, MatchOnce)(
               V("^[[:xdigit:]]+$"), V("deadBEEF09"), 0U, &matched));
  TEST_EXPECT_TRUE(ctx, matched);

  /* Word boundary & multiline anchors */
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, RegexUtil, MatchOnce)(
               V("\\bcat\\b"), V("concatenate"), 0U, &matched));
  TEST_EXPECT_FALSE(ctx, matched);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, RegexUtil, MatchOnce)(
               V("\\bcat\\b"), V("the cat sat"), 0U, &matched));
  TEST_EXPECT_TRUE(ctx, matched);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, RegexUtil, MatchOnce)(
               V("^line2$"), V("line1\nline2\nline3"),
               (uint32_t)CNS(Pattern, RegexFlag, MULTILINE), &matched));
  TEST_EXPECT_TRUE(ctx, matched);

  /* UTF-8 literal */
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, RegexUtil, MatchOnce)(
               V("caf\xC3\xA9+"), V("un caf\xC3\xA9\xC3\xA9!"), 0U, &matched));
  TEST_EXPECT_TRUE(ctx, matched);
}

static void CaseRegexErrorsAndAntiReDoS(MODULE_TYPE(Test, Context) *ctx,
                                        void *context) {
  (void)context;
  MODULE_TYPE(Pattern, Regex) re;
  memset(&re, 0, sizeof(re));
  MODULE_TYPE(Pattern, RegexError) err;

  /* Backreference rejected as UNSUPPORTED_FEATURE */
  TEST_EXPECT_STATUS_EQ(
      ctx, MODULE_FUNC(Pattern, Regex, Compile)(&re, V("(a)\\1"), 0U, &err),
      STATUS_CONST(NOT_SUPPORTED));
  TEST_EXPECT_EQ_I64(ctx, (int64_t)err.kind,
                     (int64_t)CNS(Pattern, RegexErrorKind, UNSUPPORTED_FEATURE));

  /* Lookahead rejected as UNSUPPORTED_FEATURE */
  TEST_EXPECT_STATUS_EQ(
      ctx, MODULE_FUNC(Pattern, Regex, Compile)(&re, V("a(?=b)"), 0U, &err),
      STATUS_CONST(NOT_SUPPORTED));
  TEST_EXPECT_EQ_I64(ctx, (int64_t)err.kind,
                     (int64_t)CNS(Pattern, RegexErrorKind, UNSUPPORTED_FEATURE));

  /* Unclosed group */
  TEST_EXPECT_STATUS_EQ(
      ctx, MODULE_FUNC(Pattern, Regex, Compile)(&re, V("(abc"), 0U, &err),
      STATUS_CONST(INCOMPLETE_SEQUENCE));
  TEST_EXPECT_EQ_I64(ctx, (int64_t)err.kind,
                     (int64_t)CNS(Pattern, RegexErrorKind, UNCLOSED_GROUP));

  /* Invalid quantifier {3,2} */
  TEST_EXPECT_STATUS_EQ(
      ctx, MODULE_FUNC(Pattern, Regex, Compile)(&re, V("a{3,2}"), 0U, &err),
      STATUS_CONST(INVALID_SEQUENCE));
  TEST_EXPECT_EQ_I64(ctx, (int64_t)err.kind,
                     (int64_t)CNS(Pattern, RegexErrorKind, INVALID_QUANTIFIER));

  /* Classic ReDoS: (a+)+b on 64 'a's */
  char manyA[65];
  memset(manyA, 'a', 64U);
  manyA[64] = '\0';
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, Compile)(&re, V("(a+)+b"), 0U, &err));
  TEST_EXPECT_FALSE(ctx, MODULE_FUNC(Pattern, Regex, IsMatch)(&re, V(manyA)));
  MODULE_FUNC(Pattern, Regex, Destroy)(&re);

  /* Classic ReDoS: (a?){25}a{25} on 25 'a's */
  char twentyFiveA[26];
  memset(twentyFiveA, 'a', 25U);
  twentyFiveA[25] = '\0';
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Regex, Compile)(&re, V("(a?){25}a{25}"), 0U, &err));
  TEST_EXPECT_TRUE(
      ctx, MODULE_FUNC(Pattern, Regex, FullMatch)(&re, V(twentyFiveA)));
  MODULE_FUNC(Pattern, Regex, Destroy)(&re);
}

/* ========================================================================== */
/* Property Tests                                                             */
/* ========================================================================== */

static bool PropGlobEscapeMatchesSelf(MODULE_TYPE(Test, Context) *ctx,
                                      MODULE_TYPE(Test, Gen) *gen,
                                      void *context) {
  (void)context;
  char raw[32];
  size_t rawLen = 0U;
  if (MODULE_FUNC(Test, Gen, AsciiString)(gen, raw, sizeof(raw), 0U, 24U,
                                          &rawLen) != STATUS_CONST(SUCCESS)) {
    return false;
  }
  char esc[80];
  size_t escLen = 0U;
  MODULE_TYPE(Text, View8) rawView =
      MODULE_FUNC(Text, View8, Create)(raw, rawLen);
  if (MODULE_FUNC(Pattern, Glob, Escape)(rawView, esc, sizeof(esc), &escLen) !=
      STATUS_CONST(SUCCESS)) {
    return false;
  }
  MODULE_TYPE(Text, View8) escView =
      MODULE_FUNC(Text, View8, Create)(esc, escLen);
  return MODULE_FUNC(Test, Assert, IsTrue)(
      ctx, __FILE__, (uint32_t)__LINE__, "Glob_Match(Escape(s), s)",
      MODULE_FUNC(Pattern, Glob, Match)(escView, rawView));
}

static bool PropRegexEscapeMatchesSelf(MODULE_TYPE(Test, Context) *ctx,
                                       MODULE_TYPE(Test, Gen) *gen,
                                       void *context) {
  (void)context;
  char raw[32];
  size_t rawLen = 0U;
  if (MODULE_FUNC(Test, Gen, AsciiString)(gen, raw, sizeof(raw), 0U, 24U,
                                          &rawLen) != STATUS_CONST(SUCCESS)) {
    return false;
  }
  char esc[80];
  size_t escLen = 0U;
  MODULE_TYPE(Text, View8) rawView =
      MODULE_FUNC(Text, View8, Create)(raw, rawLen);
  if (MODULE_FUNC(Pattern, RegexUtil, Escape)(rawView, esc, sizeof(esc), &escLen) !=
      STATUS_CONST(SUCCESS)) {
    return false;
  }
  MODULE_TYPE(Text, View8) escView =
      MODULE_FUNC(Text, View8, Create)(esc, escLen);
  MODULE_TYPE(Pattern, Regex) re;
  memset(&re, 0, sizeof(re));
  MODULE_TYPE(Pattern, RegexError) err;
  if (MODULE_FUNC(Pattern, Regex, Compile)(&re, escView, 0U, &err) !=
      STATUS_CONST(SUCCESS)) {
    return false;
  }
  bool ok = MODULE_FUNC(Pattern, Regex, FullMatch)(&re, rawView);
  MODULE_FUNC(Pattern, Regex, Destroy)(&re);
  return MODULE_FUNC(Test, Assert, IsTrue)(
      ctx, __FILE__, (uint32_t)__LINE__, "Regex_FullMatch(Escape(s), s)", ok);
}

static void CasePropertyEscapes(MODULE_TYPE(Test, Context) *ctx,
                                void *context) {
  (void)context;
  MODULE_TYPE(Test, PropertyOptions) opts;
  opts.trials = 64U;
  opts.seed = 0x50415454U;

  TDELEGATE(TestPropertyFn) gProp =
      DELEGATE_FUNC(TestPropertyFn_Bind)(PropGlobEscapeMatchesSelf, NULL);
  TDELEGATE(TestPropertyFn) rProp =
      DELEGATE_FUNC(TestPropertyFn_Bind)(PropRegexEscapeMatchesSelf, NULL);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Test, Property, CheckInContext)(
               ctx, "GlobEscapeMatchesSelf", gProp, &opts));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Test, Property, CheckInContext)(
               ctx, "RegexEscapeMatchesSelf", rProp, &opts));
}

/* ========================================================================== */
/* Walk Tests                                                                 */
/* ========================================================================== */

static bool OnWalkCount(const MODULE_TYPE(Pattern, WalkEntry) *entry,
                        void *context) {
  size_t *count = (size_t *)context;
  (void)entry;
  (*count)++;
  return true;
}

static bool OnWalkStopAfterOne(const MODULE_TYPE(Pattern, WalkEntry) *entry,
                               void *context) {
  size_t *count = (size_t *)context;
  (void)entry;
  (*count)++;
  return false;
}

static void WriteEmptyFile(const char *path) {
  FILE *f = fopen(path, "wb");
  if (f != NULL) {
    fclose(f);
  }
}

static void CaseWalkGlob(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  char tmpDir[384];
  char root[512];
  char nested[576];
  char fileA[576];
  char fileB[576];
  char fileC[576];
  char fileD[640];
  size_t req = 0U;

  TEST_ASSERT_STATUS_OK(
      ctx, MODULE_FUNC(File, Path, TempDir)(tmpDir, sizeof(tmpDir), &req));

  unsigned long pid = 0UL;
#if OS_WINDOWS
  pid = (unsigned long)GetCurrentProcessId();
#elif !OS_WASI
  pid = (unsigned long)getpid();
#endif

  char leaf[64];
  snprintf(leaf, sizeof(leaf), "cosmeron_pattern_walk_test_%lu", pid);
  TEST_ASSERT_STATUS_OK(
      ctx, MODULE_FUNC(File, Path, Join)(tmpDir, leaf, root, sizeof(root), &req));
  TEST_ASSERT_STATUS_OK(
      ctx, MODULE_FUNC(File, Path, Join)(root, "sub/nested", nested,
                                         sizeof(nested), &req));
  TEST_ASSERT_STATUS_OK(
      ctx, MODULE_FUNC(File, Path, Join)(root, "a.c", fileA, sizeof(fileA), &req));
  TEST_ASSERT_STATUS_OK(
      ctx, MODULE_FUNC(File, Path, Join)(root, "b.h", fileB, sizeof(fileB), &req));
  TEST_ASSERT_STATUS_OK(
      ctx, MODULE_FUNC(File, Path, Join)(root, "sub/c.c", fileC, sizeof(fileC),
                                         &req));
  TEST_ASSERT_STATUS_OK(
      ctx, MODULE_FUNC(File, Path, Join)(nested, "d.c", fileD, sizeof(fileD),
                                         &req));

  (void)MODULE_FUNC(File, Directory, RemoveAll)(root);
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(File, Directory, CreateAll)(root));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(File, Directory, CreateAll)(nested));

  WriteEmptyFile(fileA);
  WriteEmptyFile(fileB);
  WriteEmptyFile(fileC);
  WriteEmptyFile(fileD);

  size_t count = 0U;
  TDELEGATE(PatternWalkFn) cb =
      DELEGATE_FUNC(PatternWalkFn_Bind)(OnWalkCount, &count);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Walk, Glob)(root, V("**/*.c"), NULL, cb));
  TEST_EXPECT_EQ_U64(ctx, count, 3U);

  count = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Walk, Glob)(root, V("*.h"), NULL, cb));
  TEST_EXPECT_EQ_U64(ctx, count, 1U);

  count = 0U;
  TDELEGATE(PatternWalkFn) stopCb =
      DELEGATE_FUNC(PatternWalkFn_Bind)(OnWalkStopAfterOne, &count);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Pattern, Walk, Glob)(root, V("**/*.c"), NULL, stopCb));
  TEST_EXPECT_EQ_U64(ctx, count, 1U);

  (void)MODULE_FUNC(File, Directory, RemoveAll)(root);
}

/* ========================================================================== */
/* Entry Point                                                                */
/* ========================================================================== */

int main(void) {
  MODULE_TYPE(Test, Suite) suite;
  memset(&suite, 0, sizeof(suite));
  if (MODULE_FUNC(Test, Suite, Create)(&suite, "Pattern") !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }

  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "GlobBasic",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseGlobBasic, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "GlobPathAndBraces",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseGlobPathAndBraces, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "GlobMetaValidateEscape",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseGlobMetaValidateEscape, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "RegexBasicAndCaptures",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseRegexBasicAndCaptures, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "RegexFeaturesAndUtf8",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseRegexFeaturesAndUtf8, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "RegexErrorsAndAntiReDoS",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseRegexErrorsAndAntiReDoS, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "PropertyEscapes",
      DELEGATE_FUNC(TestCaseFn_Bind)(CasePropertyEscapes, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "WalkGlob",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseWalkGlob, NULL));

  MODULE_TYPE(Test, Runner) runner;
  memset(&runner, 0, sizeof(runner));
  if (MODULE_FUNC(Test, Runner, Create)(&runner) != STATUS_CONST(SUCCESS)) {
    MODULE_FUNC(Test, Suite, Destroy)(&suite);
    return 1;
  }
  (void)MODULE_FUNC(Test, Runner, AddSuite)(&runner, &suite);

  MODULE_TYPE(Test, RunnerOptions) opts;
  memset(&opts, 0, sizeof(opts));
  opts.format = MODULE_CONST(Test, OutputFormat, PRETTY);

  MODULE_TYPE(Test, RunSummary) summary;
  memset(&summary, 0, sizeof(summary));
  OPSTATUS st = MODULE_FUNC(Test, Runner, Run)(&runner, &opts, &summary);
  MODULE_FUNC(Test, Runner, Destroy)(&runner);
  MODULE_FUNC(Test, Suite, Destroy)(&suite);

  if (st != STATUS_CONST(SUCCESS) || summary.failed > 0U) {
    return 1;
  }
  return 0;
}
