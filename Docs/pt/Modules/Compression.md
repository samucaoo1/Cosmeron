# Compression

O módulo **Compression** fornece compressão e descompressão de dados em C11 sem dependências, leitura e escrita de arquivos ZIP/ZIP64 e utilitários atômicos de compressão de arquivos construídos sobre a Cosmic DSL para todos os alvos nativos e WebAssembly (`WASI` / `Emscripten`).

## Cabeçalhos

~~~c
#include "Cosmeron/Modules/Compression/Compression.h"
~~~

O cabeçalho guarda-chuva inclui todos os subcomponentes:

- `Modules/Compression/Codec/Codec.h`
- `Modules/Compression/Zip/Zip.h`
- `Modules/Compression/File/File.h`

---

# Visão Geral

| Subcomponente | Entidades DSL | Responsabilidade |
| --- | --- | --- |
| `Common` | `ENUM_EX(Format)`, `ENUM_EX(Level)`, `STRUCT(Buffer)`, `PACKAGE(Buffer)` | Enums de formato/nível (`DEFLATE`, `ZLIB`, `GZIP`), tipo `Buffer` com posse e alocador (`Memory_Allocator`) e `Buffer_Free`. |
| `Codec` | `PACKAGE(Codec)` | `Bound`, `Compress`, `Decompress`, `CompressAlloc`, `CompressAllocWithAllocator`, `DecompressAlloc`, `DecompressAllocWithAllocator` (DEFLATE stored, fixed Huffman e dynamic Huffman limitado em bits com RLE). |
| `Zip` | `STRUCT(ZipEntry)`, `STRUCT(ZipReader)`, `STRUCT(ZipWriter)`, `PACKAGE(ZipReader)`, `PACKAGE(ZipWriter)` | Leitura (`Open`, `OpenWithAllocator`, `Close`, `Count`, `Entry`, `Name`, `Find`, `Extract`, `ExtractAlloc`, `ExtractAllocWithAllocator`) e escrita (`Create`, `CreateWithAllocator`, `Add`, `Finish`, `Discard`) de arquivos ZIP e ZIP64 em memória. |
| `File` | `PACKAGE(File)` | `Compress` e `Decompress` de arquivos com limites de tamanho sobre `Modules/File` (`Stream` e `Content_SaveAtomic`). |

Os checksums (`CRC32` e `Adler32`) são fornecidos diretamente por `Modules/Security/Checksum`.

A emissão de `FunctionTable` pode ser desativada globalmente via `COMPRESSION_DISABLE_FUNCTION_TABLE` ou por alvo via `COMPRESSION_<TARGET>_DISABLE_FUNCTION_TABLE` (`BUFFER`, `CODEC`, `ZIP_READER`, `ZIP_WRITER`, `FILE`).
