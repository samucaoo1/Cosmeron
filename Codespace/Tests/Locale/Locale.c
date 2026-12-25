#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/Locale/Locale.h"
#include "../../Cosmeron/Modules/Test/Test.h"

#include <string.h>

static void CaseLanguageTag(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  MODULE_TYPE(Locale, LanguageTag) tag;
  char buf[32];
  size_t w = 0U;

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, LanguageTag, Parse)("pt_BR.UTF-8", &tag));
  TEST_EXPECT_TRUE(ctx, strcmp(tag.language, "pt") == 0);
  TEST_EXPECT_TRUE(ctx, tag.hasRegion && strcmp(tag.region, "BR") == 0);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, LanguageTag, Format)(&tag, buf, sizeof(buf), &w));
  TEST_EXPECT_TRUE(ctx, strcmp(buf, "pt-BR") == 0);

  MODULE_TYPE(Locale, LanguageTag) ptPt;
  MODULE_TYPE(Locale, LanguageTag) enUs;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, LanguageTag, Parse)("pt-PT", &ptPt));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, LanguageTag, Parse)("en-US", &enUs));
  TEST_EXPECT_EQ_I64(
      ctx, MODULE_FUNC(Locale, LanguageTag, MatchScore)(&tag, &tag), 100);
  TEST_EXPECT_EQ_I64(
      ctx, MODULE_FUNC(Locale, LanguageTag, MatchScore)(&tag, &ptPt), 50);
  TEST_EXPECT_EQ_I64(
      ctx, MODULE_FUNC(Locale, LanguageTag, MatchScore)(&tag, &enUs), 0);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, LanguageTag, Parse)("zh-hans-cn", &tag));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, LanguageTag, Format)(&tag, buf, sizeof(buf), &w));
  TEST_EXPECT_TRUE(ctx, strcmp(buf, "zh-Hans-CN") == 0);
}

static void CasePlural(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  MODULE_TYPE(Locale, LanguageTag) en, pt, ru, ar, ja;
  (void)MODULE_FUNC(Locale, LanguageTag, Parse)("en-US", &en);
  (void)MODULE_FUNC(Locale, LanguageTag, Parse)("pt-BR", &pt);
  (void)MODULE_FUNC(Locale, LanguageTag, Parse)("ru-RU", &ru);
  (void)MODULE_FUNC(Locale, LanguageTag, Parse)("ar", &ar);
  (void)MODULE_FUNC(Locale, LanguageTag, Parse)("ja-JP", &ja);

  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Locale, Plural, SelectInt)(&en, 0),
                     MODULE_CONST(Locale, PluralCategory, OTHER));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Locale, Plural, SelectInt)(&en, 1),
                     MODULE_CONST(Locale, PluralCategory, ONE));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Locale, Plural, SelectInt)(&pt, 0),
                     MODULE_CONST(Locale, PluralCategory, ONE));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Locale, Plural, SelectInt)(&ru, 2),
                     MODULE_CONST(Locale, PluralCategory, FEW));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Locale, Plural, SelectInt)(&ru, 11),
                     MODULE_CONST(Locale, PluralCategory, MANY));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Locale, Plural, SelectInt)(&ar, 2),
                     MODULE_CONST(Locale, PluralCategory, TWO));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Locale, Plural, SelectInt)(&ja, 1),
                     MODULE_CONST(Locale, PluralCategory, OTHER));
}

static void CaseFormatAndCatalog(MODULE_TYPE(Test, Context) *ctx,
                                 void *context) {
  (void)context;
  MODULE_TYPE(Locale, LanguageTag) ptTag, enTag;
  (void)MODULE_FUNC(Locale, LanguageTag, Parse)("pt-BR", &ptTag);
  (void)MODULE_FUNC(Locale, LanguageTag, Parse)("en-US", &enTag);

  MODULE_TYPE(Locale, LocaleProfile) ptProf, enProf;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Format, ProfileForTag)(&ptTag, &ptProf));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Format, ProfileForTag)(&enTag, &enProf));

  char out[128];
  size_t w = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Format, Currency)(&ptProf, 1234.56, NULL, out,
                                                 sizeof(out), &w));
  TEST_EXPECT_TRUE(ctx, strcmp(out, "R$ 1.234,56") == 0);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Format, Currency)(&enProf, 1234.56, NULL, out,
                                                 sizeof(out), &w));
  TEST_EXPECT_TRUE(ctx, strcmp(out, "$1,234.56") == 0);

  MODULE_TYPE(Chrono, Date) dt = {.year = 2026, .month = 12, .day = 25};
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Format, Date)(
               &ptProf, &dt, MODULE_CONST(Locale, DateStyle, SHORT), out,
               sizeof(out), &w));
  TEST_EXPECT_TRUE(ctx, strcmp(out, "25/12/2026") == 0);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Format, Date)(
               &enProf, &dt, MODULE_CONST(Locale, DateStyle, SHORT), out,
               sizeof(out), &w));
  TEST_EXPECT_TRUE(ctx, strcmp(out, "12/25/2026") == 0);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Format, Date)(
               &enProf, &dt, MODULE_CONST(Locale, DateStyle, ISO), out,
               sizeof(out), &w));
  TEST_EXPECT_TRUE(ctx, strcmp(out, "2026-12-25") == 0);

  /* Catalog with fallback & Typed TaggedUnion interpolation */
  MODULE_TYPE(Locale, Catalog) enCat, ptCat;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Catalog, Create)(&enCat, &enTag, 8U));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Catalog, Create)(&ptCat, &ptTag, 8U));
  MODULE_FUNC(Locale, Catalog, SetFallback)(&ptCat, &enCat);

  const char *enJson = "{\"hello\":\"Hello\",\"only_en\":\"Fallback\"}";
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Catalog, LoadJson)(&enCat, enJson,
                                                  strlen(enJson)));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Catalog, Add)(&ptCat, "greet",
                                             "Ol\xC3\xA1, {0}! Valor: {1}"));
  TEST_EXPECT_TRUE(
      ctx, strcmp(MODULE_FUNC(Locale, Catalog, Get)(&ptCat, "only_en"),
                  "Fallback") == 0);

  MODULE_TYPE(Locale, PluralForms) pf;
  memset(&pf, 0, sizeof(pf));
  pf.forms[MODULE_CONST(Locale, PluralCategory, ONE)] = "{count} arquivo";
  pf.forms[MODULE_CONST(Locale, PluralCategory, OTHER)] = "{count} arquivos";
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Catalog, AddPlural)(&ptCat, "files", &pf));

  MODULE_TYPE(Type, TaggedUnion) args[2];
  args[0] = MODULE_FUNC(Type, TaggedUnion, From_CString)("Cosmeron");
  args[1] = MODULE_FUNC(Type, TaggedUnion, From_Float64)(1234.5);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Catalog, Format)(&ptCat, "greet", args, 2U, out,
                                                sizeof(out), &w));
  TEST_EXPECT_TRUE(ctx, strcmp(out, "Ol\xC3\xA1, Cosmeron! Valor: 1.234,50") ==
                            0);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Locale, Catalog, FormatPlural)(&ptCat, "files", 5, NULL,
                                                      0U, out, sizeof(out),
                                                      &w));
  TEST_EXPECT_TRUE(ctx, strcmp(out, "5 arquivos") == 0);

  MODULE_FUNC(Locale, Catalog, Destroy)(&ptCat);
  MODULE_FUNC(Locale, Catalog, Destroy)(&enCat);
}

int main(void) {
  MODULE_TYPE(Test, Suite) suite;
  memset(&suite, 0, sizeof(suite));
  if (MODULE_FUNC(Test, Suite, Create)(&suite, "Locale") !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "LanguageTag",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseLanguageTag, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "Plural", DELEGATE_FUNC(TestCaseFn_Bind)(CasePlural, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "FormatAndCatalog",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseFormatAndCatalog, NULL));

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
  return (st == STATUS_CONST(SUCCESS) && summary.failed == 0U) ? 0 : 1;
}
