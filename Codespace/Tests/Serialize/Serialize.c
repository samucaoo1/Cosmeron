#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/Serialize/Serialize.h"
#include "../../Cosmeron/Modules/Test/Test.h"

#include <string.h>

typedef struct {
  int32_t x;
  int32_t y;
} TestPoint;

typedef struct {
  char name[32];
  int32_t port;
  bool tls;
  double ratio;
  TestPoint origin;
  int32_t scores[4];
  size_t scoreCount;
} TestConfig;

static const MODULE_TYPE(Serialize, FieldDescriptor) kPointFields[] = {
    SERIALIZE_FIELD(TestPoint, x, I32,
                    MODULE_CONST(Serialize, FieldFlag, REQUIRED)),
    SERIALIZE_FIELD(TestPoint, y, I32,
                    MODULE_CONST(Serialize, FieldFlag, REQUIRED)),
};

static const MODULE_TYPE(Serialize, StructSchema) kPointSchema = {
    .name = "TestPoint",
    .structSize = sizeof(TestPoint),
    .fields = kPointFields,
    .fieldCount = sizeof(kPointFields) / sizeof(kPointFields[0]),
};

static const MODULE_TYPE(Serialize, FieldDescriptor) kConfigFields[] = {
    SERIALIZE_FIELD(TestConfig, name, STRING,
                    MODULE_CONST(Serialize, FieldFlag, REQUIRED)),
    {.name = "port",
     .type = MODULE_CONST(Serialize, FieldType, I32),
     .offset = offsetof(TestConfig, port),
     .size = sizeof(int32_t),
     .flags = (uint32_t)MODULE_CONST(Serialize, FieldFlag, REQUIRED) |
              (uint32_t)MODULE_CONST(Serialize, FieldFlag, HAS_MIN_INT) |
              (uint32_t)MODULE_CONST(Serialize, FieldFlag, HAS_MAX_INT),
     .constraints = {.minInt = 1, .maxInt = 65535}},
    SERIALIZE_FIELD(TestConfig, tls, BOOL,
                    MODULE_CONST(Serialize, FieldFlag, OPTIONAL)),
    SERIALIZE_FIELD(TestConfig, ratio, F64,
                    MODULE_CONST(Serialize, FieldFlag, OPTIONAL)),
    SERIALIZE_FIELD_NESTED(TestConfig, origin, &kPointSchema,
                           MODULE_CONST(Serialize, FieldFlag, REQUIRED)),
    SERIALIZE_FIELD_ARRAY(TestConfig, scores, I32, 4U, scoreCount,
                          MODULE_CONST(Serialize, FieldFlag, OPTIONAL)),
};

static const MODULE_TYPE(Serialize, StructSchema) kConfigSchema = {
    .name = "TestConfig",
    .structSize = sizeof(TestConfig),
    .fields = kConfigFields,
    .fieldCount = sizeof(kConfigFields) / sizeof(kConfigFields[0]),
};

static void VerifyRoundTrip(MODULE_TYPE(Test, Context) *ctx,
                            MODULE_ENUM(Serialize, Format) fmt,
                            const TestConfig *src) {
  uint8_t buf[2048];
  size_t written = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Serialize, Codec, Encode)(fmt, &kConfigSchema, src, buf,
                                                 sizeof(buf), &written));
  TEST_EXPECT_TRUE(ctx, written > 0U);

  TestConfig out;
  memset(&out, 0, sizeof(out));
  MODULE_TYPE(Serialize, CodecOptions) opts = {.validateOnDecode = true,
                                               .pretty = false};
  MODULE_TYPE(Serialize, ValidationError) err;
  memset(&err, 0, sizeof(err));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Serialize, Codec, Decode)(fmt, &kConfigSchema, buf,
                                                 written, &out, &opts, &err));
  TEST_EXPECT_TRUE(ctx, strcmp(out.name, src->name) == 0);
  TEST_EXPECT_EQ_I64(ctx, out.port, src->port);
  TEST_EXPECT_EQ_U64(ctx, out.tls, src->tls);
  TEST_EXPECT_TRUE(ctx, out.ratio > 2.4 && out.ratio < 2.6);
  TEST_EXPECT_EQ_I64(ctx, out.origin.x, src->origin.x);
  TEST_EXPECT_EQ_I64(ctx, out.origin.y, src->origin.y);
  TEST_EXPECT_EQ_U64(ctx, out.scoreCount, src->scoreCount);
  TEST_EXPECT_EQ_I64(ctx, out.scores[0], src->scores[0]);
  TEST_EXPECT_EQ_I64(ctx, out.scores[1], src->scores[1]);
  TEST_EXPECT_EQ_I64(ctx, out.scores[2], src->scores[2]);
}

static void CaseSchemaValidation(MODULE_TYPE(Test, Context) *ctx,
                                 void *context) {
  (void)context;
  TestConfig cfg = {.name = "cosmeron",
                    .port = 8080,
                    .tls = true,
                    .ratio = 2.5,
                    .origin = {10, -20},
                    .scores = {1, 2, 3, 0},
                    .scoreCount = 3U};
  MODULE_TYPE(Serialize, ValidationError) err;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Serialize, Schema, Validate)(&kConfigSchema, &cfg, &err));

  cfg.port = 70000;
  TEST_EXPECT_EQ_U64(
      ctx, MODULE_FUNC(Serialize, Schema, Validate)(&kConfigSchema, &cfg, &err),
      STATUS_CONST(OUT_OF_RANGE));
  TEST_EXPECT_TRUE(ctx, err.fieldName != NULL &&
                            strcmp(err.fieldName, "port") == 0);
}

static void CaseAllFormatsRoundTrip(MODULE_TYPE(Test, Context) *ctx,
                                    void *context) {
  (void)context;
  TestConfig cfg = {.name = "cosmeron",
                    .port = 8080,
                    .tls = true,
                    .ratio = 2.5,
                    .origin = {10, -20},
                    .scores = {1, 2, 3, 0},
                    .scoreCount = 3U};
  VerifyRoundTrip(ctx, MODULE_CONST(Serialize, Format, JSON), &cfg);
  VerifyRoundTrip(ctx, MODULE_CONST(Serialize, Format, TOML), &cfg);
  VerifyRoundTrip(ctx, MODULE_CONST(Serialize, Format, YAML), &cfg);
  VerifyRoundTrip(ctx, MODULE_CONST(Serialize, Format, CBOR), &cfg);
  VerifyRoundTrip(ctx, MODULE_CONST(Serialize, Format, BINARY), &cfg);
}

int main(void) {
  MODULE_TYPE(Test, Suite) suite;
  memset(&suite, 0, sizeof(suite));
  if (MODULE_FUNC(Test, Suite, Create)(&suite, "Serialize") !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "SchemaValidation",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseSchemaValidation, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "AllFormatsRoundTrip",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseAllFormatsRoundTrip, NULL));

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
