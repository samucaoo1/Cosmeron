# Compression

The **Compression** module provides zero-dependency C11 data compression, decompression, ZIP/ZIP64 archive reading and writing, and atomic file compression helpers built on the Cosmic DSL across all native and WebAssembly (`WASI` / `Emscripten`) targets.

## Headers

~~~c
#include "Cosmeron/Modules/Compression/Compression.h"
~~~

The umbrella header includes all subcomponents:

- `Modules/Compression/Codec/Codec.h`
- `Modules/Compression/Zip/Zip.h`
- `Modules/Compression/File/File.h`

---

# Overview

| Subcomponent | DSL Entities | Responsibility |
| --- | --- | --- |
| `Common` | `ENUM_EX(Format)`, `ENUM_EX(Level)`, `STRUCT(Buffer)`, `PACKAGE(Buffer)` | Format/level enums (`DEFLATE`, `ZLIB`, `GZIP`), allocator-aware owned `Buffer` type, and `Buffer_Free`. |
| `Codec` | `PACKAGE(Codec)` | `Bound`, `Compress`, `Decompress`, `CompressAlloc`, `CompressAllocWithAllocator`, `DecompressAlloc`, `DecompressAllocWithAllocator` (stored, fixed Huffman, and length-limited dynamic Huffman DEFLATE with RLE). |
| `Zip` | `STRUCT(ZipEntry)`, `STRUCT(ZipReader)`, `STRUCT(ZipWriter)`, `PACKAGE(ZipReader)`, `PACKAGE(ZipWriter)` | In-memory ZIP and ZIP64 archive reading (`Open`, `OpenWithAllocator`, `Close`, `Count`, `Entry`, `Name`, `Find`, `Extract`, `ExtractAlloc`, `ExtractAllocWithAllocator`) and writing (`Create`, `CreateWithAllocator`, `Add`, `Finish`, `Discard`). |
| `File` | `PACKAGE(File)` | Bounded file `Compress` and `Decompress` built on `Modules/File` (`Stream` and `Content_SaveAtomic`). |

Checksums (`CRC32` and `Adler32`) are provided directly by `Modules/Security/Checksum`.

`FunctionTable` emission can be disabled globally via `COMPRESSION_DISABLE_FUNCTION_TABLE` or per target via `COMPRESSION_<TARGET>_DISABLE_FUNCTION_TABLE` (`BUFFER`, `CODEC`, `ZIP_READER`, `ZIP_WRITER`, `FILE`).
