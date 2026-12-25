#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/Encoding/Encoding.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void TestHex(void) {
  static const char *const inputs[] = {"", "f", "fo", "foo", "foob", "fooba",
                                       "foobar"};
  static const char *const expectedLower[] = {"",
                                              "66",
                                              "666f",
                                              "666f6f",
                                              "666f6f62",
                                              "666f6f6261",
                                              "666f6f626172"};
  static const char *const expectedUpper[] = {"",
                                              "66",
                                              "666F",
                                              "666F6F",
                                              "666F6F62",
                                              "666F6F6261",
                                              "666F6F626172"};
  char buf[64];
  uint8_t dec[64];
  size_t outLen = 0U;

  for (size_t i = 0U; i < 7U; ++i) {
    size_t inLen = strlen(inputs[i]);
    size_t encSize = 0U;
    assert(MODULE_FUNC(Encoding, Hex, EncodedSize)(inLen, &encSize) ==
           STATUS_CONST(SUCCESS));
    assert(encSize == inLen * 2U);

    assert(MODULE_FUNC(Encoding, Hex, Encode)(
               inputs[i], inLen, MODULE_CONST(Encoding, HexCase, LOWER), buf,
               sizeof(buf), &outLen) == STATUS_CONST(SUCCESS));
    assert(outLen == encSize);
    if (outLen > 0U) {
      assert(memcmp(buf, expectedLower[i], outLen) == 0);
    }

    assert(MODULE_FUNC(Encoding, Hex, Encode)(
               inputs[i], inLen, MODULE_CONST(Encoding, HexCase, UPPER), buf,
               sizeof(buf), &outLen) == STATUS_CONST(SUCCESS));
    assert(outLen == encSize);
    if (outLen > 0U) {
      assert(memcmp(buf, expectedUpper[i], outLen) == 0);
    }

    assert(MODULE_FUNC(Encoding, Hex, IsValid)(buf, outLen));

    size_t decSize = 0U;
    assert(MODULE_FUNC(Encoding, Hex, DecodedSize)(outLen, &decSize) ==
           STATUS_CONST(SUCCESS));
    assert(decSize == inLen);

    assert(MODULE_FUNC(Encoding, Hex, Decode)(buf, outLen, dec, sizeof(dec),
                                              &outLen) ==
           STATUS_CONST(SUCCESS));
    assert(outLen == inLen);
    if (inLen > 0U) {
      assert(memcmp(dec, inputs[i], inLen) == 0);
    }
  }

  /* Mixed case decode */
  assert(MODULE_FUNC(Encoding, Hex, Decode)("DeAdBeEf", 8U, dec, sizeof(dec),
                                            &outLen) == STATUS_CONST(SUCCESS));
  assert(outLen == 4U && dec[0] == 0xDEU && dec[1] == 0xADU &&
         dec[2] == 0xBEU && dec[3] == 0xEFU);

  /* Error cases */
  size_t sentinel = 999U;
  assert(MODULE_FUNC(Encoding, Hex, EncodedSize)(SIZE_MAX, &sentinel) ==
         STATUS_CONST(ARITHMETIC_OVERFLOW));
  assert(sentinel == 999U);
  assert(MODULE_FUNC(Encoding, Hex, DecodedSize)(3U, &sentinel) ==
         STATUS_CONST(INVALID_SEQUENCE));
  assert(!MODULE_FUNC(Encoding, Hex, IsValid)("abc", 3U));
  assert(!MODULE_FUNC(Encoding, Hex, IsValid)("zz", 2U));
  assert(MODULE_FUNC(Encoding, Hex, Encode)(
             "ab", 2U, MODULE_CONST(Encoding, HexCase, LOWER), buf, 3U,
             &sentinel) == STATUS_CONST(INSUFFICIENT_SPACE));
  assert(MODULE_FUNC(Encoding, Hex, Encode)(
             "ab", 2U, MODULE_CONST(Encoding, HexCase, LOWER), buf, 8U,
             NULL) == STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Encoding, Hex, Decode)("aG", 2U, dec, sizeof(dec),
                                            &sentinel) ==
         STATUS_CONST(INVALID_SEQUENCE));
  assert(sentinel == 999U);
  assert(MODULE_FUNC(Encoding, Hex, Decode)("aa", 2U, dec, 0U, &sentinel) ==
         STATUS_CONST(INSUFFICIENT_SPACE));
  assert(MODULE_FUNC(Encoding, Hex, Encode)(
             NULL, 0U, MODULE_CONST(Encoding, HexCase, LOWER), NULL, 0U,
             &outLen) == STATUS_CONST(SUCCESS) &&
         outLen == 0U);
}

static void TestBase64(void) {
  static const char *const inputs[] = {"", "f", "fo", "foo", "foob", "fooba",
                                       "foobar"};
  static const char *const stdExpected[] = {"",
                                            "Zg==",
                                            "Zm8=",
                                            "Zm9v",
                                            "Zm9vYg==",
                                            "Zm9vYmE=",
                                            "Zm9vYmFy"};
  static const char *const stdNoPad[] = {"",
                                         "Zg",
                                         "Zm8",
                                         "Zm9v",
                                         "Zm9vYg",
                                         "Zm9vYmE",
                                         "Zm9vYmFy"};
  char enc[64];
  uint8_t dec[64];
  size_t outLen = 0U;

  for (size_t i = 0U; i < 7U; ++i) {
    size_t inLen = strlen(inputs[i]);

    assert(MODULE_FUNC(Encoding, Base64, Encode)(
               MODULE_CONST(Encoding, Base64Variant, STANDARD), inputs[i],
               inLen, enc, sizeof(enc), &outLen) == STATUS_CONST(SUCCESS));
    assert(outLen == strlen(stdExpected[i]));
    if (outLen > 0U) {
      assert(memcmp(enc, stdExpected[i], outLen) == 0);
    }
    assert(MODULE_FUNC(Encoding, Base64, IsValid)(
        MODULE_CONST(Encoding, Base64Variant, STANDARD), enc, outLen));
    assert(MODULE_FUNC(Encoding, Base64, Decode)(
               MODULE_CONST(Encoding, Base64Variant, STANDARD), enc, outLen,
               dec, sizeof(dec), &outLen) == STATUS_CONST(SUCCESS));
    assert(outLen == inLen);
    if (inLen > 0U) {
      assert(memcmp(dec, inputs[i], inLen) == 0);
    }

    assert(MODULE_FUNC(Encoding, Base64, Encode)(
               MODULE_CONST(Encoding, Base64Variant, STANDARD_NO_PAD),
               inputs[i], inLen, enc, sizeof(enc), &outLen) ==
           STATUS_CONST(SUCCESS));
    assert(outLen == strlen(stdNoPad[i]));
    if (outLen > 0U) {
      assert(memcmp(enc, stdNoPad[i], outLen) == 0);
    }
    assert(MODULE_FUNC(Encoding, Base64, Decode)(
               MODULE_CONST(Encoding, Base64Variant, STANDARD_NO_PAD), enc,
               outLen, dec, sizeof(dec), &outLen) == STATUS_CONST(SUCCESS));
    assert(outLen == inLen);
    if (inLen > 0U) {
      assert(memcmp(dec, inputs[i], inLen) == 0);
    }
  }

  /* URL-safe alphabet check (+ and / -> - and _) */
  const uint8_t urlData[3] = {0xFBU, 0xFFU, 0xFEU};
  assert(MODULE_FUNC(Encoding, Base64, Encode)(
             MODULE_CONST(Encoding, Base64Variant, STANDARD), urlData, 3U, enc,
             sizeof(enc), &outLen) == STATUS_CONST(SUCCESS));
  assert(outLen == 4U && memcmp(enc, "+//+", 4U) == 0);
  assert(MODULE_FUNC(Encoding, Base64, Encode)(
             MODULE_CONST(Encoding, Base64Variant, URL), urlData, 3U, enc,
             sizeof(enc), &outLen) == STATUS_CONST(SUCCESS));
  assert(outLen == 4U && memcmp(enc, "-__-", 4U) == 0);
  assert(MODULE_FUNC(Encoding, Base64, Decode)(
             MODULE_CONST(Encoding, Base64Variant, URL), enc, 4U, dec,
             sizeof(dec), &outLen) == STATUS_CONST(SUCCESS));
  assert(outLen == 3U && memcmp(dec, urlData, 3U) == 0);

  /* Strict rejection of non-canonical trailing bits and bad padding */
  size_t sentinel = 777U;
  assert(MODULE_FUNC(Encoding, Base64, Decode)(
             MODULE_CONST(Encoding, Base64Variant, STANDARD), "Zh==", 4U, dec,
             sizeof(dec), &sentinel) == STATUS_CONST(INVALID_SEQUENCE));
  assert(sentinel == 777U);
  assert(!MODULE_FUNC(Encoding, Base64, IsValid)(
      MODULE_CONST(Encoding, Base64Variant, STANDARD), "Zh==", 4U));
  assert(MODULE_FUNC(Encoding, Base64, Decode)(
             MODULE_CONST(Encoding, Base64Variant, STANDARD), "Zm9=", 4U, dec,
             sizeof(dec), &sentinel) == STATUS_CONST(INVALID_SEQUENCE));
  assert(MODULE_FUNC(Encoding, Base64, Decode)(
             MODULE_CONST(Encoding, Base64Variant, STANDARD), "Zg=", 3U, dec,
             sizeof(dec), &sentinel) == STATUS_CONST(INVALID_SEQUENCE));
  assert(MODULE_FUNC(Encoding, Base64, Decode)(
             MODULE_CONST(Encoding, Base64Variant, STANDARD_NO_PAD), "Zg==", 4U,
             dec, sizeof(dec), &sentinel) == STATUS_CONST(INVALID_SEQUENCE));
  assert(MODULE_FUNC(Encoding, Base64, Decode)(
             MODULE_CONST(Encoding, Base64Variant, STANDARD_NO_PAD), "A", 1U,
             dec, sizeof(dec), &sentinel) == STATUS_CONST(INVALID_SEQUENCE));
}

static void TestBase32(void) {
  static const char *const inputs[] = {"", "f", "fo", "foo", "foob", "fooba",
                                       "foobar"};
  static const char *const stdExpected[] = {"",
                                            "MY======",
                                            "MZXQ====",
                                            "MZXW6===",
                                            "MZXW6YQ=",
                                            "MZXW6YTB",
                                            "MZXW6YTBOI======"};
  static const char *const hexExpected[] = {"",
                                            "CO======",
                                            "CPNG====",
                                            "CPNMU===",
                                            "CPNMUOG=",
                                            "CPNMUOJ1",
                                            "CPNMUOJ1E8======"};
  char enc[64];
  uint8_t dec[64];
  size_t outLen = 0U;

  for (size_t i = 0U; i < 7U; ++i) {
    size_t inLen = strlen(inputs[i]);

    assert(MODULE_FUNC(Encoding, Base32, Encode)(
               MODULE_CONST(Encoding, Base32Variant, STANDARD), inputs[i],
               inLen, enc, sizeof(enc), &outLen) == STATUS_CONST(SUCCESS));
    assert(outLen == strlen(stdExpected[i]));
    if (outLen > 0U) {
      assert(memcmp(enc, stdExpected[i], outLen) == 0);
    }
    assert(MODULE_FUNC(Encoding, Base32, IsValid)(
        MODULE_CONST(Encoding, Base32Variant, STANDARD), enc, outLen));
    assert(MODULE_FUNC(Encoding, Base32, Decode)(
               MODULE_CONST(Encoding, Base32Variant, STANDARD), enc, outLen,
               dec, sizeof(dec), &outLen) == STATUS_CONST(SUCCESS));
    assert(outLen == inLen);
    if (inLen > 0U) {
      assert(memcmp(dec, inputs[i], inLen) == 0);
    }

    assert(MODULE_FUNC(Encoding, Base32, Encode)(
               MODULE_CONST(Encoding, Base32Variant, HEX), inputs[i], inLen,
               enc, sizeof(enc), &outLen) == STATUS_CONST(SUCCESS));
    assert(outLen == strlen(hexExpected[i]));
    if (outLen > 0U) {
      assert(memcmp(enc, hexExpected[i], outLen) == 0);
    }
    assert(MODULE_FUNC(Encoding, Base32, Decode)(
               MODULE_CONST(Encoding, Base32Variant, HEX), enc, outLen, dec,
               sizeof(dec), &outLen) == STATUS_CONST(SUCCESS));
    assert(outLen == inLen);
    if (inLen > 0U) {
      assert(memcmp(dec, inputs[i], inLen) == 0);
    }
  }

  /* Crockford: round-trip, hyphens, case-insensitive, I/L->1, O->0 */
  const char *msg = "foobar";
  assert(MODULE_FUNC(Encoding, Base32, Encode)(
             MODULE_CONST(Encoding, Base32Variant, CROCKFORD), msg, 6U, enc,
             sizeof(enc), &outLen) == STATUS_CONST(SUCCESS));
  assert(outLen == 10U && memcmp(enc, "CSQPYRK1E8", 10U) == 0);
  const char *crockAliased = "csqpy-rkle8"; /* lowercase, hyphen, l->1 */
  assert(MODULE_FUNC(Encoding, Base32, Decode)(
             MODULE_CONST(Encoding, Base32Variant, CROCKFORD), crockAliased,
             strlen(crockAliased), dec, sizeof(dec), &outLen) ==
         STATUS_CONST(SUCCESS));
  assert(outLen == 6U && memcmp(dec, "foobar", 6U) == 0);

  /* Crockford O->0 alias */
  const uint8_t zeroByte = 0U;
  assert(MODULE_FUNC(Encoding, Base32, Encode)(
             MODULE_CONST(Encoding, Base32Variant, CROCKFORD), &zeroByte, 1U,
             enc, sizeof(enc), &outLen) == STATUS_CONST(SUCCESS));
  assert(outLen == 2U && memcmp(enc, "00", 2U) == 0);
  assert(MODULE_FUNC(Encoding, Base32, Decode)(
             MODULE_CONST(Encoding, Base32Variant, CROCKFORD), "oO", 2U, dec,
             sizeof(dec), &outLen) == STATUS_CONST(SUCCESS));
  assert(outLen == 1U && dec[0] == 0U);

  /* Reject invalid unpadded lengths (1, 3, 6) & non-zero trailing bits */
  assert(!MODULE_FUNC(Encoding, Base32, IsValid)(
      MODULE_CONST(Encoding, Base32Variant, STANDARD_NO_PAD), "M", 1U));
  assert(!MODULE_FUNC(Encoding, Base32, IsValid)(
      MODULE_CONST(Encoding, Base32Variant, STANDARD_NO_PAD), "MZX", 3U));
  assert(!MODULE_FUNC(Encoding, Base32, IsValid)(
      MODULE_CONST(Encoding, Base32Variant, STANDARD_NO_PAD), "MZXW6Y", 6U));
  assert(!MODULE_FUNC(Encoding, Base32, IsValid)(
      MODULE_CONST(Encoding, Base32Variant, STANDARD), "MZ======", 8U));
}

static void TestURI(void) {
  MODULE_TYPE(Encoding, URI) uri;
  const char *full = "http://user:pass@example.com:8080/p/a/t/h?q=1#frag";
  MODULE_TYPE(Text, View8) view = MODULE_FUNC(Text, View8, FromCStr)(full);
  assert(MODULE_FUNC(Encoding, URI, Parse)(view, &uri) ==
         STATUS_CONST(SUCCESS));
  assert(uri.hasScheme && uri.scheme.size == 4U &&
         memcmp(uri.scheme.data, "http", 4U) == 0);
  assert(uri.hasAuthority);
  assert(uri.hasUserInfo && uri.userInfo.size == 9U &&
         memcmp(uri.userInfo.data, "user:pass", 9U) == 0);
  assert(uri.host.size == 11U && memcmp(uri.host.data, "example.com", 11U) == 0);
  assert(uri.hasPort && uri.portNumber == 8080U);
  assert(uri.path.size == 8U && memcmp(uri.path.data, "/p/a/t/h", 8U) == 0);
  assert(uri.hasQuery && uri.query.size == 3U &&
         memcmp(uri.query.data, "q=1", 3U) == 0);
  assert(uri.hasFragment && uri.fragment.size == 4U &&
         memcmp(uri.fragment.data, "frag", 4U) == 0);

  char formatted[128];
  size_t fmtLen = 0U;
  assert(MODULE_FUNC(Encoding, URI, Format)(&uri, formatted, sizeof(formatted),
                                            &fmtLen) == STATUS_CONST(SUCCESS));
  assert(fmtLen == strlen(full) && memcmp(formatted, full, fmtLen) == 0);

  /* IPv6 literal */
  const char *ipv6 = "http://[2001:db8::1]:80/test";
  assert(MODULE_FUNC(Encoding, URI, Parse)(
             MODULE_FUNC(Text, View8, FromCStr)(ipv6), &uri) ==
         STATUS_CONST(SUCCESS));
  assert(uri.isIPv6Host && uri.host.size == 11U &&
         memcmp(uri.host.data, "2001:db8::1", 11U) == 0);
  assert(uri.hasPort && uri.portNumber == 80U);
  assert(MODULE_FUNC(Encoding, URI, Format)(&uri, formatted, sizeof(formatted),
                                            &fmtLen) == STATUS_CONST(SUCCESS));
  assert(fmtLen == strlen(ipv6) && memcmp(formatted, ipv6, fmtLen) == 0);

  /* Non-authority schemes */
  assert(MODULE_FUNC(Encoding, URI, Parse)(
             MODULE_FUNC(Text, View8, FromCStr)("mailto:user@example.com"),
             &uri) == STATUS_CONST(SUCCESS));
  assert(uri.hasScheme && !uri.hasAuthority && uri.path.size == 16U);

  assert(MODULE_FUNC(Encoding, URI, Parse)(
             MODULE_FUNC(Text, View8, FromCStr)("urn:isbn:0451450523"),
             &uri) == STATUS_CONST(SUCCESS));
  assert(uri.hasScheme && memcmp(uri.scheme.data, "urn", 3U) == 0);

  /* Port overflow */
  assert(MODULE_FUNC(Encoding, URI, Parse)(
             MODULE_FUNC(Text, View8, FromCStr)("http://example.com:70000/"),
             &uri) == STATUS_CONST(OUT_OF_RANGE));
  assert(!MODULE_FUNC(Encoding, URI, IsValid)(
      MODULE_FUNC(Text, View8, FromCStr)("http://example.com:abc/")));

  /* Percent encoding */
  const char *sample = "a b/c?d=e&f=1";
  char pEnc[128];
  char pDec[128];
  size_t pLen = 0U;

  assert(MODULE_FUNC(Encoding, URI, PercentEncode)(
             MODULE_CONST(Encoding, URIPercentMode, COMPONENT), sample,
             strlen(sample), pEnc, sizeof(pEnc), &pLen) ==
         STATUS_CONST(SUCCESS));
  assert(pLen == strlen("a%20b%2Fc%3Fd%3De%26f%3D1") &&
         memcmp(pEnc, "a%20b%2Fc%3Fd%3De%26f%3D1", pLen) == 0);
  assert(MODULE_FUNC(Encoding, URI, PercentDecode)(
             MODULE_CONST(Encoding, URIPercentMode, COMPONENT), pEnc, pLen,
             pDec, sizeof(pDec), &pLen) == STATUS_CONST(SUCCESS));
  assert(pLen == strlen(sample) && memcmp(pDec, sample, pLen) == 0);

  assert(MODULE_FUNC(Encoding, URI, PercentEncode)(
             MODULE_CONST(Encoding, URIPercentMode, PATH), "a b/c", 5U, pEnc,
             sizeof(pEnc), &pLen) == STATUS_CONST(SUCCESS));
  assert(pLen == 7U && memcmp(pEnc, "a%20b/c", 7U) == 0);

  assert(MODULE_FUNC(Encoding, URI, PercentEncode)(
             MODULE_CONST(Encoding, URIPercentMode, QUERY), "a/b?c d", 7U, pEnc,
             sizeof(pEnc), &pLen) == STATUS_CONST(SUCCESS));
  assert(pLen == 9U && memcmp(pEnc, "a/b?c%20d", 9U) == 0);

  assert(MODULE_FUNC(Encoding, URI, PercentEncode)(
             MODULE_CONST(Encoding, URIPercentMode, FORM), "hello world!", 12U,
             pEnc, sizeof(pEnc), &pLen) == STATUS_CONST(SUCCESS));
  assert(pLen == 14U && memcmp(pEnc, "hello+world%21", 14U) == 0);
  assert(MODULE_FUNC(Encoding, URI, PercentDecode)(
             MODULE_CONST(Encoding, URIPercentMode, FORM), pEnc, pLen, pDec,
             sizeof(pDec), &pLen) == STATUS_CONST(SUCCESS));
  assert(pLen == 12U && memcmp(pDec, "hello world!", 12U) == 0);

  assert(MODULE_FUNC(Encoding, URI, PercentDecode)(
             MODULE_CONST(Encoding, URIPercentMode, COMPONENT), "%2", 2U, pDec,
             sizeof(pDec), &pLen) == STATUS_CONST(INCOMPLETE_SEQUENCE));
  assert(MODULE_FUNC(Encoding, URI, PercentDecode)(
             MODULE_CONST(Encoding, URIPercentMode, COMPONENT), "%ZZ", 3U, pDec,
             sizeof(pDec), &pLen) == STATUS_CONST(INVALID_SEQUENCE));
}

static void TestUUID(void) {
  MODULE_TYPE(Encoding, UUID) nilUuid = MODULE_FUNC(Encoding, UUID, Nil)();
  MODULE_TYPE(Encoding, UUID) maxUuid = MODULE_FUNC(Encoding, UUID, Max)();
  assert(MODULE_FUNC(Encoding, UUID, IsNil)(nilUuid));
  assert(MODULE_FUNC(Encoding, UUID, IsMax)(maxUuid));
  assert(MODULE_FUNC(Encoding, UUID, Compare)(nilUuid, maxUuid) ==
         COMPARISON_CONST(LOWER));

  char out[64];
  size_t outLen = 0U;
  MODULE_TYPE(Encoding, UUID) u;
  MODULE_TYPE(Encoding, UUID) parsed;

  /* V3 official vector */
  const char *name = "www.example.com";
  assert(MODULE_FUNC(Encoding, UUID, GenerateV3)(
             MODULE_FUNC(Encoding, UUID, NamespaceDNS)(), name, strlen(name),
             &u) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, UUID, Format)(
             u, MODULE_CONST(Encoding, UUIDFormat, CANONICAL), out, sizeof(out),
             &outLen) == STATUS_CONST(SUCCESS));
  assert(outLen == 36U &&
         memcmp(out, "5df41881-3aed-3515-88a7-2f4a814cf09e", 36U) == 0);
  assert(MODULE_FUNC(Encoding, UUID, GetVersion)(u) ==
         MODULE_CONST(Encoding, UUIDVersion, V3));

  /* V5 official vector */
  assert(MODULE_FUNC(Encoding, UUID, GenerateV5)(
             MODULE_FUNC(Encoding, UUID, NamespaceDNS)(), name, strlen(name),
             &u) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, UUID, Format)(
             u, MODULE_CONST(Encoding, UUIDFormat, CANONICAL), out, sizeof(out),
             &outLen) == STATUS_CONST(SUCCESS));
  assert(outLen == 36U &&
         memcmp(out, "2ed6657d-e927-568b-95e1-2665a8aea6a2", 36U) == 0);
  assert(MODULE_FUNC(Encoding, UUID, GetVersion)(u) ==
         MODULE_CONST(Encoding, UUIDVersion, V5));

  /* Format COMPACT & URN and Parse all 3 */
  assert(MODULE_FUNC(Encoding, UUID, Format)(
             u, MODULE_CONST(Encoding, UUIDFormat, COMPACT), out, sizeof(out),
             &outLen) == STATUS_CONST(SUCCESS));
  assert(outLen == 32U &&
         memcmp(out, "2ed6657de927568b95e12665a8aea6a2", 32U) == 0);
  assert(MODULE_FUNC(Encoding, UUID, Parse)(
             MODULE_FUNC(Text, View8, Create)(out, outLen), &parsed) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, UUID, Compare)(u, parsed) == COMPARISON_CONST(EQUAL));

  assert(MODULE_FUNC(Encoding, UUID, Format)(
             u, MODULE_CONST(Encoding, UUIDFormat, URN), out, sizeof(out),
             &outLen) == STATUS_CONST(SUCCESS));
  assert(outLen == 45U &&
         memcmp(out, "urn:uuid:2ed6657d-e927-568b-95e1-2665a8aea6a2", 45U) ==
             0);
  assert(MODULE_FUNC(Encoding, UUID, Parse)(
             MODULE_FUNC(Text, View8, Create)(out, outLen), &parsed) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, UUID, Compare)(u, parsed) == COMPARISON_CONST(EQUAL));

  /* V4 generation */
  assert(MODULE_FUNC(Encoding, UUID, GenerateV4)(&u) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, UUID, GetVersion)(u) ==
         MODULE_CONST(Encoding, UUIDVersion, V4));
  assert((u.bytes[8] & 0xC0U) == 0x80U);

  /* V7 generation and timestamp extraction */
  const uint8_t rnd10[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  uint64_t ts = UINT64_C(1700000000123);
  MODULE_TYPE(Encoding, UUID) v7a, v7b;
  assert(MODULE_FUNC(Encoding, UUID, GenerateV7WithTimestamp)(ts, rnd10, &v7a) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, UUID, GenerateV7WithTimestamp)(ts + 1ULL, rnd10,
                                                              &v7b) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, UUID, GetVersion)(v7a) ==
         MODULE_CONST(Encoding, UUIDVersion, V7));
  uint64_t extracted = 0ULL;
  assert(MODULE_FUNC(Encoding, UUID, TimestampMs)(v7a, &extracted) ==
         STATUS_CONST(SUCCESS));
  assert(extracted == ts);
  assert(MODULE_FUNC(Encoding, UUID, Compare)(v7a, v7b) == COMPARISON_CONST(LOWER));
  assert(MODULE_FUNC(Encoding, UUID, GenerateV7)(&u) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, UUID, GetVersion)(u) ==
         MODULE_CONST(Encoding, UUIDVersion, V7));
  assert(MODULE_FUNC(Encoding, UUID, GenerateV7WithTimestamp)(
             UINT64_C(0x1000000000000), rnd10, &u) ==
         STATUS_CONST(ARITHMETIC_OVERFLOW));
}

static void TestULID(void) {
  const uint8_t zeroRnd[10] = {0};
  const uint8_t maxRnd[10] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                              0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  MODULE_TYPE(Encoding, ULID) u1, u2, parsed;
  char text[32];
  size_t textLen = 0U;

  /* Known zero ULID */
  assert(MODULE_FUNC(Encoding, ULID, GenerateWithTimestamp)(0ULL, zeroRnd,
                                                            &u1) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, ULID, Format)(u1, text, sizeof(text), &textLen) ==
         STATUS_CONST(SUCCESS));
  assert(textLen == 26U &&
         memcmp(text, "00000000000000000000000000", 26U) == 0);

  /* Max valid ULID */
  assert(MODULE_FUNC(Encoding, ULID, GenerateWithTimestamp)(
             UINT64_C(0xFFFFFFFFFFFF), maxRnd, &u2) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, ULID, Format)(u2, text, sizeof(text), &textLen) ==
         STATUS_CONST(SUCCESS));
  assert(textLen == 26U &&
         memcmp(text, "7ZZZZZZZZZZZZZZZZZZZZZZZZZ", 26U) == 0);
  assert(MODULE_FUNC(Encoding, ULID, TimestampMs)(u2) ==
         UINT64_C(0xFFFFFFFFFFFF));

  /* Overflow ULID rejected */
  assert(MODULE_FUNC(Encoding, ULID, Parse)(
             MODULE_FUNC(Text, View8, FromCStr)("80000000000000000000000000"),
             &parsed) == STATUS_CONST(ARITHMETIC_OVERFLOW));

  /* Monotonic increment & overflow */
  MODULE_TYPE(Encoding, ULID) last;
  assert(MODULE_FUNC(Encoding, ULID, GenerateWithTimestamp)(
             UINT64_C(0xFFFFFFFFFFFF), zeroRnd, &last) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, ULID, GenerateMonotonic)(&last, &u1) ==
         STATUS_CONST(SUCCESS));
  assert(u1.bytes[15] == 1U);
  assert(MODULE_FUNC(Encoding, ULID, GenerateMonotonic)(&last, &u2) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, ULID, Compare)(u1, u2) == COMPARISON_CONST(LOWER));

  assert(MODULE_FUNC(Encoding, ULID, GenerateWithTimestamp)(
             UINT64_C(0xFFFFFFFFFFFF), maxRnd, &last) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, ULID, GenerateMonotonic)(&last, &u1) ==
         STATUS_CONST(ARITHMETIC_OVERFLOW));

  /* Generate & round-trip with aliasing */
  assert(MODULE_FUNC(Encoding, ULID, Generate)(&u1) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, ULID, Format)(u1, text, sizeof(text), &textLen) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, ULID, Parse)(
             MODULE_FUNC(Text, View8, Create)(text, textLen), &parsed) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, ULID, Compare)(u1, parsed) == COMPARISON_CONST(EQUAL));
}

static void TestWire(void) {
  assert(MODULE_FUNC(Encoding, Wire, ZigZagEncode32)(0) == 0U);
  assert(MODULE_FUNC(Encoding, Wire, ZigZagEncode32)(-1) == 1U);
  assert(MODULE_FUNC(Encoding, Wire, ZigZagEncode32)(1) == 2U);
  assert(MODULE_FUNC(Encoding, Wire, ZigZagEncode32)(-2) == 3U);
  assert(MODULE_FUNC(Encoding, Wire, ZigZagDecode32)(
             MODULE_FUNC(Encoding, Wire, ZigZagEncode32)(INT32_MIN)) ==
         INT32_MIN);
  assert(MODULE_FUNC(Encoding, Wire, ZigZagDecode32)(
             MODULE_FUNC(Encoding, Wire, ZigZagEncode32)(INT32_MAX)) ==
         INT32_MAX);
  assert(MODULE_FUNC(Encoding, Wire, ZigZagDecode64)(
             MODULE_FUNC(Encoding, Wire, ZigZagEncode64)(INT64_MIN)) ==
         INT64_MIN);
  assert(MODULE_FUNC(Encoding, Wire, ZigZagDecode64)(
             MODULE_FUNC(Encoding, Wire, ZigZagEncode64)(INT64_MAX)) ==
         INT64_MAX);

  uint8_t buffer[128];
  MODULE_TYPE(Memory, Stream) ws;
  MODULE_TYPE(Memory, Stream) rs;
  assert(MODULE_FUNC(Memory, Stream, InitWrite)(&ws, buffer, sizeof(buffer)) ==
         STATUS_CONST(SUCCESS));

  const uint64_t uvals[] = {0ULL, 1ULL, 127ULL, 128ULL, 16384ULL, UINT64_MAX};
  for (size_t i = 0U; i < 6U; ++i) {
    assert(MODULE_FUNC(Encoding, Wire, WriteULEB128)(&ws, uvals[i]) ==
           STATUS_CONST(SUCCESS));
  }
  const int64_t svals[] = {0, -1, 1, -64, 63, INT64_MIN, INT64_MAX};
  for (size_t i = 0U; i < 7U; ++i) {
    assert(MODULE_FUNC(Encoding, Wire, WriteSLEB128)(&ws, svals[i]) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_FUNC(Encoding, Wire, WriteVarint64)(&ws, svals[i]) ==
           STATUS_CONST(SUCCESS));
  }
  assert(MODULE_FUNC(Encoding, Wire, WriteFloat32LE)(&ws, 3.25f) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, Wire, WriteFloat32BE)(&ws, -1.5f) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, Wire, WriteFloat64LE)(&ws, 3.141592653589793) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, Wire, WriteFloat64BE)(&ws, -2.718281828459045) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, Wire, WriteLengthPrefixed)(&ws, "hello", 5U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, Wire, WriteLengthPrefixed)(&ws, "world", 5U) ==
         STATUS_CONST(SUCCESS));

  size_t written = MODULE_FUNC(Memory, Stream, Position)(&ws);
  assert(MODULE_FUNC(Memory, Stream, InitRead)(&rs, buffer, written) ==
         STATUS_CONST(SUCCESS));

  for (size_t i = 0U; i < 6U; ++i) {
    uint64_t v = 0ULL;
    assert(MODULE_FUNC(Encoding, Wire, ReadULEB128)(&rs, &v) ==
           STATUS_CONST(SUCCESS));
    assert(v == uvals[i]);
  }
  for (size_t i = 0U; i < 7U; ++i) {
    int64_t s = 0;
    int64_t z = 0;
    assert(MODULE_FUNC(Encoding, Wire, ReadSLEB128)(&rs, &s) ==
           STATUS_CONST(SUCCESS));
    assert(s == svals[i]);
    assert(MODULE_FUNC(Encoding, Wire, ReadVarint64)(&rs, &z) ==
           STATUS_CONST(SUCCESS));
    assert(z == svals[i]);
  }
  float f32l = 0.0f, f32b = 0.0f;
  double f64l = 0.0, f64b = 0.0;
  assert(MODULE_FUNC(Encoding, Wire, ReadFloat32LE)(&rs, &f32l) ==
         STATUS_CONST(SUCCESS) && f32l == 3.25f);
  assert(MODULE_FUNC(Encoding, Wire, ReadFloat32BE)(&rs, &f32b) ==
         STATUS_CONST(SUCCESS) && f32b == -1.5f);
  assert(MODULE_FUNC(Encoding, Wire, ReadFloat64LE)(&rs, &f64l) ==
         STATUS_CONST(SUCCESS) && f64l == 3.141592653589793);
  assert(MODULE_FUNC(Encoding, Wire, ReadFloat64BE)(&rs, &f64b) ==
         STATUS_CONST(SUCCESS) && f64b == -2.718281828459045);

  char lp[16];
  size_t lpLen = 0U;
  assert(MODULE_FUNC(Encoding, Wire, ReadLengthPrefixed)(&rs, lp, sizeof(lp),
                                                         &lpLen) ==
         STATUS_CONST(SUCCESS));
  assert(lpLen == 5U && memcmp(lp, "hello", 5U) == 0);

  MODULE_TYPE(Memory, Stream) slice;
  assert(MODULE_FUNC(Encoding, Wire, ReadLengthPrefixedSlice)(&rs, &slice) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Stream, Remaining)(&slice) == 5U);
  assert(memcmp(MODULE_FUNC(Memory, Stream, Data)(&slice), "world", 5U) == 0);

  /* Overflow ULEB128 (10th byte = 0x02) */
  uint8_t badUleb[10] = {0x80, 0x80, 0x80, 0x80, 0x80,
                         0x80, 0x80, 0x80, 0x80, 0x02};
  uint64_t dummy = 0ULL;
  assert(MODULE_FUNC(Memory, Stream, InitRead)(&rs, badUleb, sizeof(badUleb)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, Wire, ReadULEB128)(&rs, &dummy) ==
         STATUS_CONST(ARITHMETIC_OVERFLOW));

  /* Truncated ULEB128 */
  uint8_t truncUleb[1] = {0x80};
  assert(MODULE_FUNC(Memory, Stream, InitRead)(&rs, truncUleb, 1U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, Wire, ReadULEB128)(&rs, &dummy) ==
         STATUS_CONST(INCOMPLETE_SEQUENCE));
}

static void TestCBOR(void) {
  uint8_t buf[256];
  MODULE_TYPE(Memory, Stream) ws;
  MODULE_TYPE(Memory, Stream) rs;
  MODULE_TYPE(Encoding, CBORHeader) hdr;

  /* RFC 8949 Appendix A byte vectors */
  assert(MODULE_FUNC(Memory, Stream, InitWrite)(&ws, buf, sizeof(buf)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteUnsigned)(&ws, 0ULL) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Stream, Position)(&ws) == 1U && buf[0] == 0x00U);

  assert(MODULE_FUNC(Memory, Stream, InitWrite)(&ws, buf, sizeof(buf)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteUnsigned)(&ws, 24ULL) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Stream, Position)(&ws) == 2U &&
         buf[0] == 0x18U && buf[1] == 0x18U);

  assert(MODULE_FUNC(Memory, Stream, InitWrite)(&ws, buf, sizeof(buf)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteNegative)(&ws, -1) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Stream, Position)(&ws) == 1U && buf[0] == 0x20U);

  assert(MODULE_FUNC(Memory, Stream, InitWrite)(&ws, buf, sizeof(buf)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteNegative)(&ws, -1000) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Memory, Stream, Position)(&ws) == 3U &&
         buf[0] == 0x39U && buf[1] == 0x03U && buf[2] == 0xE7U);

  /* Float16 0xF9 0x3C 0x00 -> 1.0 */
  uint8_t f16One[3] = {0xF9U, 0x3CU, 0x00U};
  assert(MODULE_FUNC(Memory, Stream, InitRead)(&rs, f16One, 3U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, ReadHeader)(&rs, &hdr) ==
         STATUS_CONST(SUCCESS));
  assert(hdr.isFloat && fabs(hdr.floatValue - 1.0) < 1e-12);

  /* Composite round-trip + SkipValue */
  assert(MODULE_FUNC(Memory, Stream, InitWrite)(&ws, buf, sizeof(buf)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteMapHeader)(&ws, 2ULL) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteText)(&ws, "k1", 2U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteInt64)(&ws, INT64_MIN) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteText)(&ws, "k2", 2U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteArrayHeader)(&ws, 3ULL) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteBool)(&ws, true) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteNull)(&ws) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteFloat64)(&ws, 42.5) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, WriteUndefined)(&ws) ==
         STATUS_CONST(SUCCESS));

  size_t len = MODULE_FUNC(Memory, Stream, Position)(&ws);

  /* Skip the entire map and read trailing undefined */
  assert(MODULE_FUNC(Memory, Stream, InitRead)(&rs, buf, len) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, SkipValue)(&rs) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, ReadHeader)(&rs, &hdr) ==
         STATUS_CONST(SUCCESS));
  assert(hdr.majorType == MODULE_CONST(Encoding, CBORMajorType, SIMPLE) &&
         hdr.argument == (uint64_t)MODULE_CONST(Encoding, CBORSimple, UNDEFINED));

  /* Read map fields explicitly */
  assert(MODULE_FUNC(Memory, Stream, InitRead)(&rs, buf, len) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Encoding, CBOR, ReadHeader)(&rs, &hdr) ==
         STATUS_CONST(SUCCESS));
  assert(hdr.majorType == MODULE_CONST(Encoding, CBORMajorType, MAP) &&
         hdr.argument == 2ULL);
  char text[16];
  size_t textLen = 0U;
  assert(MODULE_FUNC(Encoding, CBOR, ReadText)(&rs, text, sizeof(text),
                                               &textLen) ==
         STATUS_CONST(SUCCESS));
  assert(textLen == 2U && memcmp(text, "k1", 2U) == 0);
  int64_t i64 = 0;
  assert(MODULE_FUNC(Encoding, CBOR, ReadInt64)(&rs, &i64) ==
         STATUS_CONST(SUCCESS));
  assert(i64 == INT64_MIN);
}

int main(void) {
  TestHex();
  TestBase64();
  TestBase32();
  TestURI();
  TestUUID();
  TestULID();
  TestWire();
  TestCBOR();
  printf("Encoding tests PASSED (all 8 packages).\n");
  return 0;
}
