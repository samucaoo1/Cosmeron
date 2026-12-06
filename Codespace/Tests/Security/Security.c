#include "../../Cosmeron/Modules/Security/Security.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void AssertDigestHex(const MODULE_TYPE(Security, Digest) *digest,
                            const char *expectedLower) {
  char hex[MODULE_CONST(Security, DigestLimit, MAX_HEX_LENGTH)];
  assert(MODULE_FUNC(Security, Digest, ToHex)(digest, hex, sizeof(hex),
                                              false) == STATUS_CONST(SUCCESS));
  assert(strcmp(hex, expectedLower) == 0);
}

static CMPOUT DigestComparator(const void *left, const void *right,
                               void *context) {
  (void)context;
  return MODULE_FUNC(Security, Digest, Compare)(
      (const MODULE_TYPE(Security, Digest) *)left,
      (const MODULE_TYPE(Security, Digest) *)right);
}

static void TestDigest(void) {
  MODULE_TYPE(Security, Digest) a;
  MODULE_TYPE(Security, Digest) b;
  MODULE_FUNC(Security, Digest, Init)(&a);
  MODULE_FUNC(Security, Digest, Init)(&b);

  const uint8_t sample[8] = {0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x02, 0x03, 0x04};
  assert(MODULE_CALL(Security, Digest, Set, (&a, sample, sizeof(sample))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Security, Digest, Length, (&a)) == 8U);
  assert(memcmp(MODULE_CALL(Security, Digest, Bytes, (&a)), sample, 8U) == 0);

  char hex[MODULE_CONST(Security, DigestLimit, MAX_HEX_LENGTH)];
  assert(MODULE_CALL(Security, Digest, ToHex, (&a, hex, 16U, false)) ==
         STATUS_CONST(INSUFFICIENT_SPACE));
  assert(MODULE_CALL(Security, Digest, ToHex,
                     (&a, hex, sizeof(hex), false)) == STATUS_CONST(SUCCESS));
  assert(strcmp(hex, "deadbeef01020304") == 0);
  assert(MODULE_CALL(Security, Digest, ToHex,
                     (&a, hex, sizeof(hex), true)) == STATUS_CONST(SUCCESS));
  assert(strcmp(hex, "DEADBEEF01020304") == 0);

  uint32_t u32 = 0U;
  uint64_t u64 = 0ULL;
  assert(MODULE_CALL(Security, Digest, ToUInt32, (&a, &u32)) ==
         STATUS_CONST(SUCCESS));
  assert(u32 == UINT32_C(0xDEADBEEF));
  assert(MODULE_CALL(Security, Digest, ToUInt64, (&a, &u64)) ==
         STATUS_CONST(SUCCESS));
  assert(u64 == UINT64_C(0xDEADBEEF01020304));

  assert(MODULE_CALL(Security, Digest, FromHex, (&b, "DeAdBeEf01020304")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Security, Digest, Equal, (&a, &b)));
  assert(MODULE_CALL(Security, Digest, Compare, (&a, &b)) ==
         COMPARISON_CONST(EQUAL));

  /* Delegate comparator */
  TDELEGATE(Comparison) cmp = DELEGATE_FUNC(Comparison_Bind)(DigestComparator,
                                                             NULL);
  assert(DELEGATE_IS_VALID(cmp));
  assert(DELEGATE_CALL(cmp, &a, &b) == COMPARISON_CONST(EQUAL));

  /* Error cases for FromHex & Set */
  assert(MODULE_CALL(Security, Digest, FromHex, (&b, "abc")) ==
         STATUS_CONST(INVALID_SEQUENCE));
  assert(MODULE_CALL(Security, Digest, FromHex, (&b, "zz")) ==
         STATUS_CONST(INVALID_SEQUENCE));

  char tooLongHex[(65U * 2U) + 1U];
  memset(tooLongHex, 'a', sizeof(tooLongHex) - 1U);
  tooLongHex[sizeof(tooLongHex) - 1U] = '\0';
  assert(MODULE_CALL(Security, Digest, FromHex, (&b, tooLongHex)) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_CALL(Security, Digest, Set, (&b, NULL, 1U)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Security, Digest, Set, (&b, tooLongHex, 65U)) ==
         STATUS_CONST(OUT_OF_RANGE));

  /* Short digest ToUInt32 / ToUInt64 & ordering */
  const uint8_t shortBytes[2] = {0x01, 0x02};
  assert(MODULE_CALL(Security, Digest, Set, (&b, shortBytes, 2U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Security, Digest, ToUInt32, (&b, &u32)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Security, Digest, ToUInt64, (&b, &u64)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(!MODULE_CALL(Security, Digest, Equal, (&a, &b)));
  assert(MODULE_CALL(Security, Digest, Compare, (&b, &a)) ==
         COMPARISON_CONST(LOWER));
  assert(MODULE_CALL(Security, Digest, Compare, (&a, &b)) ==
         COMPARISON_CONST(HIGHER));

  /* Same length, different content */
  const uint8_t alt[8] = {0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x02, 0x03, 0x05};
  assert(MODULE_CALL(Security, Digest, Set, (&b, alt, sizeof(alt))) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Security, Digest, Equal, (&a, &b)));
  assert(MODULE_CALL(Security, Digest, Compare, (&a, &b)) ==
         COMPARISON_CONST(LOWER));
  assert(DELEGATE_CALL(cmp, &b, &a) == COMPARISON_CONST(HIGHER));

  /* Clear zeroes bytes and resets length */
  MODULE_CALL(Security, Digest, Clear, (&a));
  assert(MODULE_CALL(Security, Digest, Length, (&a)) == 0U);
  for (size_t i = 0U; i < MODULE_CONST(Security, DigestLimit, MAX_BYTES);
       ++i) {
    assert(a.bytes[i] == 0U);
  }
}

static void TestCRC32(void) {
  MODULE_TYPE(Security, Digest) d;
  uint32_t val = 0U;

  assert(MODULE_CALL(Security, CRC32, Compute, ("", 0U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt32)(&d, &val) ==
         STATUS_CONST(SUCCESS));
  assert(val == UINT32_C(0x00000000));

  const char *vec = "123456789";
  assert(MODULE_CALL(Security, CRC32, Compute, (vec, 9U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt32)(&d, &val) ==
         STATUS_CONST(SUCCESS));
  assert(val == UINT32_C(0xCBF43926));

  /* Incremental vs ComputeUInt32 */
  MODULE_TYPE(Security, CRC32State) ctx;
  MODULE_CALL(Security, CRC32, Init, (&ctx));
  MODULE_CALL(Security, CRC32, Update, (&ctx, vec, 4U));
  MODULE_CALL(Security, CRC32, Update, (&ctx, vec + 4U, 5U));
  assert(MODULE_CALL(Security, CRC32, FinalUInt32, (&ctx)) ==
         UINT32_C(0xCBF43926));

  uint32_t part = MODULE_CALL(Security, CRC32, ComputeUInt32, (0U, vec, 4U));
  uint32_t full =
      MODULE_CALL(Security, CRC32, ComputeUInt32, (part, vec + 4U, 5U));
  assert(full == UINT32_C(0xCBF43926));

  assert(MODULE_CALL(Security, CRC32, Compute, (NULL, 1U, &d)) ==
         STATUS_CONST(INVALID_ARGUMENT));
}

static void TestAdler32(void) {
  MODULE_TYPE(Security, Digest) d;
  uint32_t val = 0U;

  assert(MODULE_CALL(Security, Adler32, Compute, ("", 0U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt32)(&d, &val) ==
         STATUS_CONST(SUCCESS));
  assert(val == UINT32_C(0x00000001));

  const char *wiki = "Wikipedia";
  assert(MODULE_CALL(Security, Adler32, Compute, (wiki, 9U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt32)(&d, &val) ==
         STATUS_CONST(SUCCESS));
  assert(val == UINT32_C(0x11E60398));

  /* Large buffer (> ADLER32_NMAX = 5552) to test modulo batching */
  uint8_t big[7000];
  for (size_t i = 0U; i < sizeof(big); ++i) {
    big[i] = (uint8_t)(i & 0xFFU);
  }
  assert(MODULE_CALL(Security, Adler32, Compute, (big, sizeof(big), &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt32)(&d, &val) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Security, Adler32State) ctx;
  MODULE_CALL(Security, Adler32, Init, (&ctx));
  MODULE_CALL(Security, Adler32, Update, (&ctx, big, 3000U));
  MODULE_CALL(Security, Adler32, Update, (&ctx, big + 3000U, 4000U));
  assert(MODULE_CALL(Security, Adler32, FinalUInt32, (&ctx)) == val);

  uint32_t u = MODULE_CALL(Security, Adler32, ComputeUInt32,
                           (1U, wiki, 4U));
  u = MODULE_CALL(Security, Adler32, ComputeUInt32, (u, wiki + 4U, 5U));
  assert(u == UINT32_C(0x11E60398));
}

static void TestFNV(void) {
  MODULE_TYPE(Security, Digest) d;
  uint32_t u32 = 0U;
  uint64_t u64 = 0ULL;

  /* FNV-1 32-bit */
  assert(MODULE_CALL(Security, FNV, V1_32, Compute, ("", 0U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt32)(&d, &u32) ==
         STATUS_CONST(SUCCESS));
  assert(u32 == UINT32_C(0x811C9DC5));

  assert(MODULE_CALL(Security, FNV, V1_32, Compute, ("foobar", 6U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt32)(&d, &u32) ==
         STATUS_CONST(SUCCESS));
  assert(u32 == UINT32_C(0x31F0B262));

  /* FNV-1a 32-bit */
  assert(MODULE_CALL(Security, FNV, V1a_32, Compute, ("", 0U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt32)(&d, &u32) ==
         STATUS_CONST(SUCCESS));
  assert(u32 == UINT32_C(0x811C9DC5));

  assert(MODULE_CALL(Security, FNV, V1a_32, Compute, ("foobar", 6U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt32)(&d, &u32) ==
         STATUS_CONST(SUCCESS));
  assert(u32 == UINT32_C(0xBF9CF968));

  /* FNV-1 64-bit */
  assert(MODULE_CALL(Security, FNV, V1_64, Compute, ("", 0U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt64)(&d, &u64) ==
         STATUS_CONST(SUCCESS));
  assert(u64 == UINT64_C(0xCBF29CE484222325));

  assert(MODULE_CALL(Security, FNV, V1_64, Compute, ("foobar", 6U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt64)(&d, &u64) ==
         STATUS_CONST(SUCCESS));
  assert(u64 == UINT64_C(0x340D8765A4DDA9C2));

  /* FNV-1a 64-bit */
  assert(MODULE_CALL(Security, FNV, V1a_64, Compute, ("", 0U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt64)(&d, &u64) ==
         STATUS_CONST(SUCCESS));
  assert(u64 == UINT64_C(0xCBF29CE484222325));

  assert(MODULE_CALL(Security, FNV, V1a_64, Compute, ("foobar", 6U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt64)(&d, &u64) ==
         STATUS_CONST(SUCCESS));
  assert(u64 == UINT64_C(0x85944171F73967E8));

  /* Incremental FNV-1a 64-bit */
  MODULE_TYPE(Security, FNV64State) ctx64;
  MODULE_CALL(Security, FNV, V1a_64, Init, (&ctx64));
  MODULE_CALL(Security, FNV, V1a_64, Update, (&ctx64, "foo", 3U));
  MODULE_CALL(Security, FNV, V1a_64, Update, (&ctx64, "bar", 3U));
  assert(MODULE_CALL(Security, FNV, V1a_64, FinalUInt64, (&ctx64)) ==
         UINT64_C(0x85944171F73967E8));
}

static void TestMD5(void) {
  MODULE_TYPE(Security, Digest) d;

  assert(MODULE_CALL(Security, MD5, Compute, ("", 0U, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(&d, "d41d8cd98f00b204e9800998ecf8427e");

  assert(MODULE_CALL(Security, MD5, Compute, ("a", 1U, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(&d, "0cc175b9c0f1b6a831c399e269772661");

  assert(MODULE_CALL(Security, MD5, Compute, ("abc", 3U, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(&d, "900150983cd24fb0d6963f7d28e17f72");

  const char *msg = "message digest";
  assert(MODULE_CALL(Security, MD5, Compute, (msg, strlen(msg), &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(&d, "f96b697d7cb7938d525a2f31aaf161d0");

  const char *az = "abcdefghijklmnopqrstuvwxyz";
  assert(MODULE_CALL(Security, MD5, Compute, (az, strlen(az), &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(&d, "c3fcd3d76192e4007dfb496cca67e13b");

  /* 56-byte boundary input (exercises 2-block padding) */
  const char *b56 =
      "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
  assert(strlen(b56) == 56U);
  assert(MODULE_CALL(Security, MD5, Compute, (b56, 56U, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(&d, "8215ef0796a20bcaaae116d3876c664a");

  /* Chunked streaming vs one-shot */
  MODULE_TYPE(Security, MD5State) ctx;
  MODULE_CALL(Security, MD5, Init, (&ctx));
  MODULE_CALL(Security, MD5, Update, (&ctx, b56, 17U));
  MODULE_CALL(Security, MD5, Update, (&ctx, b56 + 17U, 39U));
  MODULE_TYPE(Security, Digest) d2;
  assert(MODULE_CALL(Security, MD5, Final, (&ctx, &d2)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Security, Digest, Equal, (&d, &d2)));
}

static void TestSHA256(void) {
  MODULE_TYPE(Security, Digest) d;

  assert(MODULE_CALL(Security, SHA256, Compute, ("", 0U, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &d,
      "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");

  assert(MODULE_CALL(Security, SHA256, Compute, ("abc", 3U, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &d,
      "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

  const char *b56 =
      "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
  assert(MODULE_CALL(Security, SHA256, Compute, (b56, 56U, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &d,
      "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");

  /* Multi-block (>128 bytes) chunked streaming vs one-shot */
  uint8_t buf[200];
  for (size_t i = 0U; i < sizeof(buf); ++i) {
    buf[i] = (uint8_t)('A' + (i % 26U));
  }
  assert(MODULE_CALL(Security, SHA256, Compute, (buf, sizeof(buf), &d)) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Security, SHA256State) ctx;
  MODULE_CALL(Security, SHA256, Init, (&ctx));
  MODULE_CALL(Security, SHA256, Update, (&ctx, buf, 63U));
  MODULE_CALL(Security, SHA256, Update, (&ctx, buf + 63U, 65U));
  MODULE_CALL(Security, SHA256, Update, (&ctx, buf + 128U, 72U));
  MODULE_TYPE(Security, Digest) d2;
  assert(MODULE_CALL(Security, SHA256, Final, (&ctx, &d2)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Security, Digest, Equal, (&d, &d2)));
}

static void TestConstantTime(void) {
  uint8_t a[16];
  uint8_t b[16];
  for (size_t i = 0U; i < sizeof(a); ++i) {
    a[i] = (uint8_t)(i + 1U);
    b[i] = (uint8_t)(i + 1U);
  }

  assert(MODULE_CALL(Security, ConstantTime, Equal, (a, b, sizeof(a))));
  assert(MODULE_CALL(Security, ConstantTime, Equal, (a, b, 0U)));
  assert(MODULE_CALL(Security, ConstantTime, Equal, (NULL, NULL, 4U)));
  assert(!MODULE_CALL(Security, ConstantTime, Equal, (a, NULL, 4U)));

  b[0] ^= 0x01U;
  assert(!MODULE_CALL(Security, ConstantTime, Equal, (a, b, sizeof(a))));
  b[0] ^= 0x01U;
  b[15] ^= 0x80U;
  assert(!MODULE_CALL(Security, ConstantTime, Equal, (a, b, sizeof(a))));

  MODULE_CALL(Security, ConstantTime, Zero, (a, sizeof(a)));
  for (size_t i = 0U; i < sizeof(a); ++i) {
    assert(a[i] == 0U);
  }
}

static void TestCRC32C(void) {
  MODULE_TYPE(Security, Digest) d;
  uint32_t val = 0U;

  assert(MODULE_CALL(Security, CRC32C, Compute, ("", 0U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt32)(&d, &val) ==
         STATUS_CONST(SUCCESS));
  assert(val == UINT32_C(0x00000000));

  const char *vec = "123456789";
  assert(MODULE_CALL(Security, CRC32C, Compute, (vec, 9U, &d)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, ToUInt32)(&d, &val) ==
         STATUS_CONST(SUCCESS));
  assert(val == UINT32_C(0xE3069283));

  MODULE_TYPE(Security, CRC32CState) ctx;
  MODULE_CALL(Security, CRC32C, Init, (&ctx));
  MODULE_CALL(Security, CRC32C, Update, (&ctx, vec, 4U));
  MODULE_CALL(Security, CRC32C, Update, (&ctx, vec + 4U, 5U));
  assert(MODULE_CALL(Security, CRC32C, FinalUInt32, (&ctx)) ==
         UINT32_C(0xE3069283));

  uint32_t part = MODULE_CALL(Security, CRC32C, ComputeUInt32, (0U, vec, 4U));
  uint32_t full =
      MODULE_CALL(Security, CRC32C, ComputeUInt32, (part, vec + 4U, 5U));
  assert(full == UINT32_C(0xE3069283));
}

static void TestSipHash(void) {
  uint8_t key[16];
  for (size_t i = 0U; i < sizeof(key); ++i) {
    key[i] = (uint8_t)i;
  }

  uint64_t val = 0ULL;
  assert(MODULE_CALL(Security, SipHash, ComputeUInt64, (key, "", 0U, &val)) ==
         STATUS_CONST(SUCCESS));
  assert(val == UINT64_C(0x726FDB47DD0E0E31));

  uint8_t msg[15];
  for (size_t i = 0U; i < sizeof(msg); ++i) {
    msg[i] = (uint8_t)i;
  }
  assert(MODULE_CALL(Security, SipHash, ComputeUInt64,
                     (key, msg, sizeof(msg), &val)) == STATUS_CONST(SUCCESS));
  assert(val == UINT64_C(0xA129CA6149BE45E5));

  MODULE_TYPE(Security, SipHashState) ctx;
  assert(MODULE_CALL(Security, SipHash, Init, (&ctx, key)) ==
         STATUS_CONST(SUCCESS));
  MODULE_CALL(Security, SipHash, Update, (&ctx, msg, 3U));
  MODULE_CALL(Security, SipHash, Update, (&ctx, msg + 3U, 7U));
  MODULE_CALL(Security, SipHash, Update, (&ctx, msg + 10U, 5U));
  MODULE_TYPE(Security, Digest) d;
  assert(MODULE_CALL(Security, SipHash, Final, (&ctx, &d)) ==
         STATUS_CONST(SUCCESS));
  uint64_t dVal = 0ULL;
  assert(MODULE_FUNC(Security, Digest, ToUInt64)(&d, &dVal) ==
         STATUS_CONST(SUCCESS));
  assert(dVal == UINT64_C(0xA129CA6149BE45E5));
}

static void TestSHA512(void) {
  MODULE_TYPE(Security, Digest) d;

  assert(MODULE_CALL(Security, SHA512, Compute, ("", 0U, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &d,
      "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce"
      "47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e");

  assert(MODULE_CALL(Security, SHA512, Compute, ("abc", 3U, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &d,
      "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a"
      "2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f");

  const char *b112 =
      "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmno"
      "ijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu";
  assert(strlen(b112) == 112U);
  assert(MODULE_CALL(Security, SHA512, Compute, (b112, 112U, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &d,
      "8e959b75dae313da8cf4f72814fc143f8f7779c6eb9f7fa17299aeadb6889018"
      "501d289e4900f7e4331b99dec4b5433ac7d329eeb6dd26545e96e55b874be909");

  MODULE_TYPE(Security, SHA512State) ctx;
  MODULE_CALL(Security, SHA512, Init, (&ctx));
  MODULE_CALL(Security, SHA512, Update, (&ctx, b112, 50U));
  MODULE_CALL(Security, SHA512, Update, (&ctx, b112 + 50U, 62U));
  MODULE_TYPE(Security, Digest) d2;
  assert(MODULE_CALL(Security, SHA512, Final, (&ctx, &d2)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Security, Digest, Equal, (&d, &d2)));
}

static void TestHMAC(void) {
  MODULE_TYPE(Security, Digest) d;

  /* RFC 4231 Test Case 1 */
  uint8_t key1[20];
  memset(key1, 0x0BU, sizeof(key1));
  const char *data1 = "Hi There";
  assert(MODULE_CALL(Security, HMAC, SHA256, Compute,
                     (key1, sizeof(key1), data1, 8U, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &d,
      "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");

  assert(MODULE_CALL(Security, HMAC, SHA512, Compute,
                     (key1, sizeof(key1), data1, 8U, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &d,
      "87aa7cdea5ef619d4ff0b4241a1d6cb02379f4e2ce4ec2787ad0b30545e17cde"
      "daa833b7d6b8a702038b274eaea3f4e4be9d914eeb61f1702e696c203a126854");

  /* RFC 4231 Test Case 2 */
  const char *key2 = "Jefe";
  const char *data2 = "what do ya want for nothing?";
  assert(MODULE_CALL(Security, HMAC, SHA256, Compute,
                     (key2, 4U, data2, 28U, &d)) == STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &d,
      "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");

  /* RFC 4231 Test Case 6 (key > block size = 131 bytes) */
  uint8_t key6[131];
  memset(key6, 0xAAU, sizeof(key6));
  const char *data6 = "Test Using Larger Than Block-Size Key - Hash Key First";
  assert(MODULE_CALL(Security, HMAC, SHA256, Compute,
                     (key6, sizeof(key6), data6, strlen(data6), &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &d,
      "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54");

  assert(MODULE_CALL(Security, HMAC, SHA512, Compute,
                     (key6, sizeof(key6), data6, strlen(data6), &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &d,
      "80b24263c7c1a3ebb71493c1dd7be8b49b46d1f41b4aeec1121b013783f8f352"
      "6b56d037e05f2598bd0fd2215d6a1e5295e64f73f63f0aec8b915a985d786598");

  /* Streaming HMAC-SHA256 */
  MODULE_TYPE(Security, HMACSHA256State) ctx;
  assert(MODULE_CALL(Security, HMAC, SHA256, Init, (&ctx, key2, 4U)) ==
         STATUS_CONST(SUCCESS));
  MODULE_CALL(Security, HMAC, SHA256, Update, (&ctx, data2, 10U));
  MODULE_CALL(Security, HMAC, SHA256, Update, (&ctx, data2 + 10U, 18U));
  assert(MODULE_CALL(Security, HMAC, SHA256, Final, (&ctx, &d)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &d,
      "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
}

static void TestHKDF(void) {
  /* RFC 5869 Test Case 1 */
  uint8_t ikm1[22];
  memset(ikm1, 0x0BU, sizeof(ikm1));
  const uint8_t salt1[13] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06,
                           0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c};
  const uint8_t info1[10] = {0xf0, 0xf1, 0xf2, 0xf3, 0xf4,
                           0xf5, 0xf6, 0xf7, 0xf8, 0xf9};

  MODULE_TYPE(Security, Digest) prk;
  assert(MODULE_CALL(Security, HKDF, SHA256, Extract,
                     (salt1, sizeof(salt1), ikm1, sizeof(ikm1), &prk)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &prk,
      "077709362c2e32df0ddc3f0dc47bba6390b6c73bb50f9c3122ec844ad7c2b3e5");

  uint8_t okm1[42];
  assert(MODULE_CALL(Security, HKDF, SHA256, Derive,
                     (salt1, sizeof(salt1), ikm1, sizeof(ikm1), info1,
                      sizeof(info1), okm1, sizeof(okm1))) ==
         STATUS_CONST(SUCCESS));
  MODULE_TYPE(Security, Digest) okmDigest;
  assert(MODULE_FUNC(Security, Digest, Set)(&okmDigest, okm1, sizeof(okm1)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &okmDigest,
      "3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf"
      "34007208d5b887185865");

  /* RFC 5869 Test Case 3 (empty salt & empty info) */
  uint8_t okm3[42];
  assert(MODULE_CALL(Security, HKDF, SHA256, Derive,
                     (NULL, 0U, ikm1, sizeof(ikm1), NULL, 0U, okm3,
                      sizeof(okm3))) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Security, Digest, Set)(&okmDigest, okm3, sizeof(okm3)) ==
         STATUS_CONST(SUCCESS));
  AssertDigestHex(
      &okmDigest,
      "8da4e775a563c18f715f802a063c5a31b8a11f5c5ee1879ec3454e5f3c738d2d"
      "9d201395faa4b61a96c8");

  /* Out-of-range length (> 255 * 32) */
  uint8_t dummy;
  assert(MODULE_CALL(Security, HKDF, SHA256, Expand,
                     (prk.bytes, prk.length, NULL, 0U, &dummy,
                      (255U * 32U) + 1U)) == STATUS_CONST(OUT_OF_RANGE));
}

int main(void) {
  TestConstantTime();
  TestDigest();
  TestCRC32();
  TestCRC32C();
  TestAdler32();
  TestFNV();
  TestSipHash();
  TestMD5();
  TestSHA256();
  TestSHA512();
  TestHMAC();
  TestHKDF();
  printf("Security tests passed!\n");
  return 0;
}
