#pragma once

#include "../Codec/Codec.h"
#include "../../File/File.h"

/* ========================================================================== */
/* Package Declaration: Compression_File                                      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Compression,
    PACKAGE(File,
        OPERATION(Compress,
                  (MODULE_ENUM(Compression, Format) format,
                   const char *sourcePath, const char *destinationPath,
                   int level, size_t maxInput)),
        OPERATION(Decompress,
                  (MODULE_ENUM(Compression, Format) format,
                   const char *sourcePath, const char *destinationPath,
                   size_t maxInput, size_t maxOutput))
    )
));

#include "Impl/File.impl"

/* EOF */
