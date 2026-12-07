# Security

The **Security** module provides zero-dependency C11 constant-time primitives, digests, non-cryptographic and keyed checksums, cryptographic hash functions, message authentication codes (HMAC), and key derivation (HKDF) across all targets including WASI/WASM.

## Headers

~~~c
#include "Cosmeron/Modules/Security/Security.h"
~~~

The umbrella header includes all 4 subcomponents:

- `Modules/Security/ConstantTime/ConstantTime.h`
- `Modules/Security/Digest/Digest.h`
- `Modules/Security/Checksum/Checksum.h` (`CRC32.h`, `CRC32C.h`, `Adler32.h`, `FNV.h`, `SipHash.h`)
- `Modules/Security/Crypto/Crypto.h` (`MD5.h`, `SHA256.h`, `SHA512.h`, `HMAC.h`, `HKDF.h`)

---

# Overview

| Subcomponent | DSL Entities | Responsibility |
| --- | --- | --- |
| `ConstantTime` | `PACKAGE(ConstantTime)` | `Zero` (volatile memory wiping) and `Equal` (constant-time buffer comparison). |
| `Digest` | `ENUM_EX(DigestLimit)`, `OBJECT(Digest)` | Fixed-capacity digest container (up to 64 bytes): `Set`, `Clear` (volatile zeroing), `ToHex`, `FromHex`, `ToUInt32`, `ToUInt64`, `Bytes`, `Length`, `Equal` (constant-time), `Compare` (`CMPOUT`). |
| `CRC32` | `STRUCT(CRC32State)`, `PACKAGE(CRC32)` | Table-accelerated IEEE 802.3 CRC-32 (`Init`, `Update`, `FinalUInt32`, `Final`, `Compute`, `ComputeUInt32`). |
| `CRC32C` | `STRUCT(CRC32CState)`, `PACKAGE(CRC32C)` | Table-accelerated Castagnoli CRC-32C (`Init`, `Update`, `FinalUInt32`, `Final`, `Compute`, `ComputeUInt32`). |
| `Adler32` | `STRUCT(Adler32State)`, `PACKAGE(Adler32)` | RFC 1950 Adler-32 (`Init`, `Update`, `FinalUInt32`, `Final`, `Compute`, `ComputeUInt32`). |
| `FNV` | `STRUCT(FNV32State)`, `STRUCT(FNV64State)`, `PACKAGE(FNV)` | `SPACE(V1_32)`, `SPACE(V1a_32)`, `SPACE(V1_64)`, and `SPACE(V1a_64)`. |
| `SipHash` | `ENUM_EX(SipHashSpec)`, `STRUCT(SipHashState)`, `PACKAGE(SipHash)` | Keyed SipHash-2-4 (128-bit key, 64-bit MAC/hash) for HashDoS-resistant hashing. |
| `MD5` | `ENUM_EX(MD5Spec)`, `STRUCT(MD5State)`, `PACKAGE(MD5)` | RFC 1321 MD5 128-bit digest (`Init`, `Update`, `Final`, `Compute`). **Legacy/compatibility only — do not use for cryptographic security.** |
| `SHA256` | `ENUM_EX(SHA256Spec)`, `STRUCT(SHA256State)`, `PACKAGE(SHA256)` | FIPS 180-4 SHA-256 256-bit digest (`Init`, `Update`, `Final`, `Compute`). |
| `SHA512` | `ENUM_EX(SHA512Spec)`, `STRUCT(SHA512State)`, `PACKAGE(SHA512)` | FIPS 180-4 SHA-512 512-bit digest (`Init`, `Update`, `Final`, `Compute`). |
| `HMAC` | `STRUCT(HMACSHA256State)`, `STRUCT(HMACSHA512State)`, `PACKAGE(HMAC)` | RFC 2104 `SPACE(SHA256)` and `SPACE(SHA512)` (`Init`, `Update`, `Final`, `Compute`). |
| `HKDF` | `PACKAGE(HKDF)` | RFC 5869 `SPACE(SHA256)` key derivation (`Extract`, `Expand`, `Derive`). |

`FunctionTable` emission can be disabled globally via `SECURITY_DISABLE_FUNCTION_TABLE` or per target via `SECURITY_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Quick Reference

## One-Shot Hashing & HMAC

~~~c
MODULE_TYPE(Security, Digest) digest;
char hex[MODULE_CONST(Security, DigestLimit, MAX_HEX_LENGTH)];

if (MODULE_CALL(Security, SHA256, Compute, ("abc", 3U, &digest)) == STATUS_CONST(SUCCESS)) {
  MODULE_CALL(Security, Digest, ToHex, (&digest, hex, sizeof(hex), false));
}

MODULE_CALL(Security, HMAC, SHA256, Compute, ("secret", 6U, "payload", 7U, &digest));
~~~

## Key Derivation (HKDF-SHA256)

~~~c
uint8_t okm[32];
MODULE_CALL(Security, HKDF, SHA256, Derive,
            (salt, saltLen, ikm, ikmLen, info, infoLen, okm, sizeof(okm)));
MODULE_CALL(Security, ConstantTime, Zero, (okm, sizeof(okm)));
~~~
