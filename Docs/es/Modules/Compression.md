# Compression

El módulo **Compression** proporciona compresión y descompresión de datos en C11 sin dependencias, lectura y escritura de archivos ZIP/ZIP64 y utilidades atómicas de compresión de archivos construidas sobre la Cosmic DSL para todos los destinos nativos y WebAssembly (`WASI` / `Emscripten`).

## Encabezados

~~~c
#include "Cosmeron/Modules/Compression/Compression.h"
~~~

El encabezado principal incluye todos los subcomponentes:

- `Modules/Compression/Codec/Codec.h`
- `Modules/Compression/Zip/Zip.h`
- `Modules/Compression/File/File.h`

---

# Descripción General

| Subcomponente | Entidades DSL | Responsabilidad |
| --- | --- | --- |
| `Common` | `ENUM_EX(Format)`, `ENUM_EX(Level)`, `STRUCT(Buffer)`, `PACKAGE(Buffer)` | Enums de formato/nivel (`DEFLATE`, `ZLIB`, `GZIP`), tipo `Buffer` con propiedad y asignador (`Memory_Allocator`) y `Buffer_Free`. |
| `Codec` | `PACKAGE(Codec)` | `Bound`, `Compress`, `Decompress`, `CompressAlloc`, `CompressAllocWithAllocator`, `DecompressAlloc`, `DecompressAllocWithAllocator` (DEFLATE stored, fixed Huffman y dynamic Huffman limitado en bits con RLE). |
| `Zip` | `STRUCT(ZipEntry)`, `STRUCT(ZipReader)`, `STRUCT(ZipWriter)`, `PACKAGE(ZipReader)`, `PACKAGE(ZipWriter)` | Lectura (`Open`, `OpenWithAllocator`, `Close`, `Count`, `Entry`, `Name`, `Find`, `Extract`, `ExtractAlloc`, `ExtractAllocWithAllocator`) y escritura (`Create`, `CreateWithAllocator`, `Add`, `Finish`, `Discard`) de archivos ZIP y ZIP64 en memoria. |
| `File` | `PACKAGE(File)` | `Compress` y `Decompress` de archivos con límites de tamaño sobre `Modules/File` (`Stream` y `Content_SaveAtomic`). |

Las sumas de verificación (`CRC32` y `Adler32`) se proporcionan directamente desde `Modules/Security/Checksum`.

La emisión de `FunctionTable` se puede desactivar globalmente con `COMPRESSION_DISABLE_FUNCTION_TABLE` o por objetivo con `COMPRESSION_<TARGET>_DISABLE_FUNCTION_TABLE` (`BUFFER`, `CODEC`, `ZIP_READER`, `ZIP_WRITER`, `FILE`).
