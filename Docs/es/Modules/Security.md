# Security

El módulo **Security** proporciona primitivas en tiempo constante, digests, sumas de verificación no criptográficas y con clave, funciones hash criptográficas, códigos de autenticación de mensajes (HMAC) y derivación de claves (HKDF) en C11 sin dependencias en todas las plataformas, incluido WASI/WASM.

## Cabeceras

~~~c
#include "Cosmeron/Modules/Security/Security.h"
~~~

La cabecera paraguas incluye los 4 subcomponentes:

- `Modules/Security/ConstantTime/ConstantTime.h`
- `Modules/Security/Digest/Digest.h`
- `Modules/Security/Checksum/Checksum.h` (`CRC32.h`, `CRC32C.h`, `Adler32.h`, `FNV.h`, `SipHash.h`)
- `Modules/Security/Crypto/Crypto.h` (`MD5.h`, `SHA256.h`, `SHA512.h`, `HMAC.h`, `HKDF.h`)

---

# Resumen

| Subcomponente | Entidades DSL | Responsabilidad |
| --- | --- | --- |
| `ConstantTime` | `PACKAGE(ConstantTime)` | `Zero` (limpieza volátil de memoria) y `Equal` (comparación de buffers en tiempo constante). |
| `Digest` | `ENUM_EX(DigestLimit)`, `OBJECT(Digest)` | Contenedor de digest de capacidad fija (hasta 64 bytes): `Set`, `Clear` (limpieza volátil), `ToHex`, `FromHex`, `ToUInt32`, `ToUInt64`, `Bytes`, `Length`, `Equal` (tiempo constante), `Compare` (`CMPOUT`). |
| `CRC32` | `STRUCT(CRC32State)`, `PACKAGE(CRC32)` | CRC-32 IEEE 802.3 acelerado por tabla (`Init`, `Update`, `FinalUInt32`, `Final`, `Compute`, `ComputeUInt32`). |
| `CRC32C` | `STRUCT(CRC32CState)`, `PACKAGE(CRC32C)` | CRC-32C Castagnoli acelerado por tabla (`Init`, `Update`, `FinalUInt32`, `Final`, `Compute`, `ComputeUInt32`). |
| `Adler32` | `STRUCT(Adler32State)`, `PACKAGE(Adler32)` | Adler-32 RFC 1950 (`Init`, `Update`, `FinalUInt32`, `Final`, `Compute`, `ComputeUInt32`). |
| `FNV` | `STRUCT(FNV32State)`, `STRUCT(FNV64State)`, `PACKAGE(FNV)` | `SPACE(V1_32)`, `SPACE(V1a_32)`, `SPACE(V1_64)` y `SPACE(V1a_64)`. |
| `SipHash` | `ENUM_EX(SipHashSpec)`, `STRUCT(SipHashState)`, `PACKAGE(SipHash)` | SipHash-2-4 con clave de 128 bits y salida de 64 bits resistente a HashDoS. |
| `MD5` | `ENUM_EX(MD5Spec)`, `STRUCT(MD5State)`, `PACKAGE(MD5)` | Digest MD5 de 128 bits RFC 1321 (`Init`, `Update`, `Final`, `Compute`). **Solo para compatibilidad heredada — no usar para seguridad criptográfica.** |
| `SHA256` | `ENUM_EX(SHA256Spec)`, `STRUCT(SHA256State)`, `PACKAGE(SHA256)` | Digest SHA-256 de 256 bits FIPS 180-4 (`Init`, `Update`, `Final`, `Compute`). |
| `SHA512` | `ENUM_EX(SHA512Spec)`, `STRUCT(SHA512State)`, `PACKAGE(SHA512)` | Digest SHA-512 de 512 bits FIPS 180-4 (`Init`, `Update`, `Final`, `Compute`). |
| `HMAC` | `STRUCT(HMACSHA256State)`, `STRUCT(HMACSHA512State)`, `PACKAGE(HMAC)` | RFC 2104 `SPACE(SHA256)` y `SPACE(SHA512)` (`Init`, `Update`, `Final`, `Compute`). |
| `HKDF` | `PACKAGE(HKDF)` | Derivación de claves RFC 5869 `SPACE(SHA256)` (`Extract`, `Expand`, `Derive`). |

La emisión de `FunctionTable` puede desactivarse globalmente mediante `SECURITY_DISABLE_FUNCTION_TABLE` o por objetivo mediante `SECURITY_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Referencia Rápida

## Hash en un Solo Paso y HMAC

~~~c
MODULE_TYPE(Security, Digest) digest;
char hex[MODULE_CONST(Security, DigestLimit, MAX_HEX_LENGTH)];

if (MODULE_CALL(Security, SHA256, Compute, ("abc", 3U, &digest)) == STATUS_CONST(SUCCESS)) {
  MODULE_CALL(Security, Digest, ToHex, (&digest, hex, sizeof(hex), false));
}

MODULE_CALL(Security, HMAC, SHA256, Compute, ("secret", 6U, "payload", 7U, &digest));
~~~

## Derivación de Claves (HKDF-SHA256)

~~~c
uint8_t okm[32];
MODULE_CALL(Security, HKDF, SHA256, Derive,
            (salt, saltLen, ikm, ikmLen, info, infoLen, okm, sizeof(okm)));
MODULE_CALL(Security, ConstantTime, Zero, (okm, sizeof(okm)));
~~~
