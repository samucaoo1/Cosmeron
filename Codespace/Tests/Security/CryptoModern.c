#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/Security/Security.h"
#include "../../Cosmeron/Modules/Test/Test.h"

#include <string.h>

static void BytesToHex(const uint8_t *bytes, size_t len, char *out) {
  static const char h[] = "0123456789abcdef";
  for (size_t i = 0U; i < len; ++i) {
    out[i * 2U] = h[bytes[i] >> 4U];
    out[i * 2U + 1U] = h[bytes[i] & 0x0FU];
  }
  out[len * 2U] = '\0';
}

/* RFC 8439 §2.8.2 */
static void CaseChaCha20Poly1305(MODULE_TYPE(Test, Context) *ctx,
                                 void *context) {
  (void)context;
  const uint8_t key[32] = {
      0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
      0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e, 0x8f,
      0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97,
      0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9f};
  const uint8_t nonce[12] = {
      0x07, 0x00, 0x00, 0x00, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47};
  const uint8_t aad[12] = {
      0x50, 0x51, 0x52, 0x53, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7};
  const char *pt =
      "Ladies and Gentlemen of the class of '99: If I could offer you only one "
      "tip for the future, sunscreen would be it.";
  size_t len = strlen(pt);
  uint8_t ct[128], dec[128], tag[16];
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Security, ChaCha20Poly1305, Seal)(
               key, nonce, aad, sizeof(aad), pt, len, ct, tag));

  char tagHex[33];
  BytesToHex(tag, 16U, tagHex);
  TEST_EXPECT_TRUE(
      ctx, strcmp(tagHex, "1ae10b594f09e26a7e902ecbd0600691") == 0);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Security, ChaCha20Poly1305, Open)(
               key, nonce, aad, sizeof(aad), ct, len, tag, dec));
  TEST_EXPECT_TRUE(ctx, memcmp(dec, pt, len) == 0);

  /* Tamper rejection */
  ct[0] ^= 0x01U;
  TEST_EXPECT_EQ_U64(
      ctx,
      MODULE_FUNC(Security, ChaCha20Poly1305, Open)(
          key, nonce, aad, sizeof(aad), ct, len, tag, dec),
      STATUS_CONST(INVALID_SEQUENCE));
  TEST_EXPECT_EQ_U64(ctx, dec[0], 0U);
}

/* PBKDF2-HMAC-SHA256 RFC 6070-equivalent test vector */
static void CasePBKDF2(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  uint8_t dk[32];
  char hex[65];
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Security, PBKDF2, SHA256)("password", 8U, "salt", 4U, 1U,
                                                 dk, 32U));
  BytesToHex(dk, 32U, hex);
  TEST_EXPECT_TRUE(
      ctx, strcmp(hex, "120fb6cffcf8b32c43e7225256c4f837a86548c92ccc3548080598"
                       "7cb70be17b") == 0);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Security, PBKDF2, SHA256)("password", 8U, "salt", 4U, 2U,
                                                 dk, 32U));
  BytesToHex(dk, 32U, hex);
  TEST_EXPECT_TRUE(
      ctx, strcmp(hex, "ae4d0c95af6b46d32d0adff928f06dd02a303f8ef3c251dfd6e2d8"
                       "5a95474c43") == 0);
}

/* RFC 9106 §5.3 Argon2id test vector */
static void CaseArgon2id(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  uint8_t pwd[32], salt[16], secret[8], ad[12], tag[32];
  memset(pwd, 0x01, sizeof(pwd));
  memset(salt, 0x02, sizeof(salt));
  memset(secret, 0x03, sizeof(secret));
  memset(ad, 0x04, sizeof(ad));
  MODULE_TYPE(Security, Argon2Params) params = {
      .variant = MODULE_CONST(Security, Argon2Variant, ID),
      .memoryKiB = 32U,
      .iterations = 3U,
      .parallelism = 4U};
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Security, Argon2, DeriveEx)(
               &params, pwd, sizeof(pwd), salt, sizeof(salt), secret,
               sizeof(secret), ad, sizeof(ad), tag, sizeof(tag)));
  char hex[65];
  BytesToHex(tag, 32U, hex);
  TEST_EXPECT_TRUE(
      ctx, strcmp(hex, "0d640df58d78766c08c037a34a8b53c9d01ef0452d75b65eb52520"
                       "e96b01e659") == 0);
}

int main(void) {
  MODULE_TYPE(Test, Suite) suite;
  memset(&suite, 0, sizeof(suite));
  if (MODULE_FUNC(Test, Suite, Create)(&suite, "SecurityModern") !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "ChaCha20Poly1305",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseChaCha20Poly1305, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "PBKDF2", DELEGATE_FUNC(TestCaseFn_Bind)(CasePBKDF2, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "Argon2id", DELEGATE_FUNC(TestCaseFn_Bind)(CaseArgon2id, NULL));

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
