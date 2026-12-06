# Security

O módulo **Security** fornece primitivos em tempo constante, digests, checksums não-criptográficos e com chave, funções de hash criptográficas, códigos de autenticação de mensagem (HMAC) e derivação de chaves (HKDF) em C11 sem dependências em todas as plataformas, incluindo WASI/WASM.

## Cabeçalhos

~~~c
#include "Cosmeron/Modules/Security/Security.h"
~~~

O cabeçalho guarda-chuva inclui os 4 subcomponentes:

- `Modules/Security/ConstantTime/ConstantTime.h`
- `Modules/Security/Digest/Digest.h`
- `Modules/Security/Checksum/Checksum.h` (`CRC32.h`, `CRC32C.h`, `Adler32.h`, `FNV.h`, `SipHash.h`)
- `Modules/Security/Crypto/Crypto.h` (`MD5.h`, `SHA256.h`, `SHA512.h`, `HMAC.h`, `HKDF.h`)

---

# Visão Geral

| Subcomponente | Entidades DSL | Responsabilidade |
| --- | --- | --- |
| `ConstantTime` | `PACKAGE(ConstantTime)` | `Zero` (limpeza volátil de memória) e `Equal` (comparação de buffers em tempo constante). |
| `Digest` | `ENUM_EX(DigestLimit)`, `OBJECT(Digest)` | Contêiner de digest de capacidade fixa (até 64 bytes): `Set`, `Clear` (limpeza volátil), `ToHex`, `FromHex`, `ToUInt32`, `ToUInt64`, `Bytes`, `Length`, `Equal` (tempo constante), `Compare` (`CMPOUT`). |
| `CRC32` | `STRUCT(CRC32State)`, `PACKAGE(CRC32)` | CRC-32 IEEE 802.3 acelerado por tabela (`Init`, `Update`, `FinalUInt32`, `Final`, `Compute`, `ComputeUInt32`). |
| `CRC32C` | `STRUCT(CRC32CState)`, `PACKAGE(CRC32C)` | CRC-32C Castagnoli acelerado por tabela (`Init`, `Update`, `FinalUInt32`, `Final`, `Compute`, `ComputeUInt32`). |
| `Adler32` | `STRUCT(Adler32State)`, `PACKAGE(Adler32)` | Adler-32 RFC 1950 (`Init`, `Update`, `FinalUInt32`, `Final`, `Compute`, `ComputeUInt32`). |
| `FNV` | `STRUCT(FNV32State)`, `STRUCT(FNV64State)`, `PACKAGE(FNV)` | `SPACE(V1_32)`, `SPACE(V1a_32)`, `SPACE(V1_64)` e `SPACE(V1a_64)`. |
| `SipHash` | `ENUM_EX(SipHashSpec)`, `STRUCT(SipHashState)`, `PACKAGE(SipHash)` | SipHash-2-4 com chave de 128 bits e saída de 64 bits resistente a HashDoS. |
| `MD5` | `ENUM_EX(MD5Spec)`, `STRUCT(MD5State)`, `PACKAGE(MD5)` | Digest MD5 de 128 bits RFC 1321 (`Init`, `Update`, `Final`, `Compute`). **Apenas para compatibilidade legada — não use para segurança criptográfica.** |
| `SHA256` | `ENUM_EX(SHA256Spec)`, `STRUCT(SHA256State)`, `PACKAGE(SHA256)` | Digest SHA-256 de 256 bits FIPS 180-4 (`Init`, `Update`, `Final`, `Compute`). |
| `SHA512` | `ENUM_EX(SHA512Spec)`, `STRUCT(SHA512State)`, `PACKAGE(SHA512)` | Digest SHA-512 de 512 bits FIPS 180-4 (`Init`, `Update`, `Final`, `Compute`). |
| `HMAC` | `STRUCT(HMACSHA256State)`, `STRUCT(HMACSHA512State)`, `PACKAGE(HMAC)` | RFC 2104 `SPACE(SHA256)` e `SPACE(SHA512)` (`Init`, `Update`, `Final`, `Compute`). |
| `HKDF` | `PACKAGE(HKDF)` | Derivação de chaves RFC 5869 `SPACE(SHA256)` (`Extract`, `Expand`, `Derive`). |

A emissão de `FunctionTable` pode ser desativada globalmente via `SECURITY_DISABLE_FUNCTION_TABLE` ou por alvo via `SECURITY_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Referência Rápida

## Hash One-Shot e HMAC

~~~c
MODULE_TYPE(Security, Digest) digest;
char hex[MODULE_CONST(Security, DigestLimit, MAX_HEX_LENGTH)];

if (MODULE_CALL(Security, SHA256, Compute, ("abc", 3U, &digest)) == STATUS_CONST(SUCCESS)) {
  MODULE_CALL(Security, Digest, ToHex, (&digest, hex, sizeof(hex), false));
}

MODULE_CALL(Security, HMAC, SHA256, Compute, ("secret", 6U, "payload", 7U, &digest));
~~~

## Derivação de Chaves (HKDF-SHA256)

~~~c
uint8_t okm[32];
MODULE_CALL(Security, HKDF, SHA256, Derive,
            (salt, saltLen, ikm, ikmLen, info, infoLen, okm, sizeof(okm)));
MODULE_CALL(Security, ConstantTime, Zero, (okm, sizeof(okm)));
~~~
