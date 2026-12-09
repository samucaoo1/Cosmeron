#pragma once

#include "../Codec/Codec.h"

/* ========================================================================== */
/* Structs & Packages: Compression_ZipReader & Compression_ZipWriter          */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Compression,
    STRUCT(ZipEntry,
        FIELDS(
            uint64_t compressedSize;
            uint64_t size;
            uint32_t crc32;
            bool directory;
            bool supported;
        )
    ),

    STRUCT(ZipReader,
        FIELDS(
            void *native;
        )
    ),

    STRUCT(ZipWriter,
        FIELDS(
            void *native;
        )
    ),

    PACKAGE(ZipReader,
        OPERATION(Open,
                  (MODULE_TYPE(Compression, ZipReader) *reader,
                   const void *data, size_t size)),
        OPERATION(OpenWithAllocator,
                  (MODULE_TYPE(Compression, ZipReader) *reader,
                   const void *data, size_t size,
                   const MODULE_TYPE(Memory, Allocator) *allocator)),
        PROCEDURE(Close, (MODULE_TYPE(Compression, ZipReader) *reader)),
        OPERATION(Count,
                  (const MODULE_TYPE(Compression, ZipReader) *reader,
                   size_t *outCount)),
        OPERATION(Entry,
                  (const MODULE_TYPE(Compression, ZipReader) *reader,
                   size_t index, MODULE_TYPE(Compression, ZipEntry) *outEntry)),
        OPERATION(Name,
                  (const MODULE_TYPE(Compression, ZipReader) *reader,
                   size_t index, char *destination, size_t capacity,
                   size_t *outSize)),
        OPERATION(Find,
                  (const MODULE_TYPE(Compression, ZipReader) *reader,
                   const char *name, size_t *outIndex)),
        OPERATION(Extract,
                  (const MODULE_TYPE(Compression, ZipReader) *reader,
                   size_t index, void *destination, size_t capacity,
                   size_t *outSize)),
        OPERATION(ExtractAlloc,
                  (const MODULE_TYPE(Compression, ZipReader) *reader,
                   size_t index, size_t maxOutput,
                   MODULE_TYPE(Compression, Buffer) *outBuffer)),
        OPERATION(ExtractAllocWithAllocator,
                  (const MODULE_TYPE(Compression, ZipReader) *reader,
                   size_t index, size_t maxOutput,
                   const MODULE_TYPE(Memory, Allocator) *allocator,
                   MODULE_TYPE(Compression, Buffer) *outBuffer))
    ),

    PACKAGE(ZipWriter,
        OPERATION(Create, (MODULE_TYPE(Compression, ZipWriter) *writer)),
        OPERATION(CreateWithAllocator,
                  (MODULE_TYPE(Compression, ZipWriter) *writer,
                   const MODULE_TYPE(Memory, Allocator) *allocator)),
        OPERATION(Add,
                  (MODULE_TYPE(Compression, ZipWriter) *writer,
                   const char *name, const void *data, size_t size, int level)),
        OPERATION(Finish,
                  (MODULE_TYPE(Compression, ZipWriter) *writer,
                   MODULE_TYPE(Compression, Buffer) *outBuffer)),
        PROCEDURE(Discard, (MODULE_TYPE(Compression, ZipWriter) *writer))
    )
));

#include "Impl/Zip.impl"

/* EOF */
