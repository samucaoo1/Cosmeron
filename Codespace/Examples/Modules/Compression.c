#include "../../Cosmeron/Modules/Compression/Compression.h"

#include <stdio.h>

int main(void) {
  const char text[] = "Cosmeron: a lib for mad scientists.";
  MODULE_TYPE(Compression, Buffer) packed = {0};
  MODULE_TYPE(Compression, Buffer) unpacked = {0};

  OPSTATUS status = MODULE_CALL(
      Compression, Codec, CompressAlloc,
      (MODULE_CONST(Compression, Format, GZIP), text, sizeof(text) - 1U,
       MODULE_CONST(Compression, Level, DEFAULT), &packed));
  if (status == STATUS_CONST(SUCCESS)) {
    status = MODULE_CALL(
        Compression, Codec, DecompressAlloc,
        (MODULE_CONST(Compression, Format, GZIP), packed.data, packed.size,
         sizeof(text) - 1U, &unpacked));
  }
  if (status == STATUS_CONST(SUCCESS)) {
    printf("%zu -> %zu bytes; restored: %.*s\n", sizeof(text) - 1U, packed.size,
           (int)unpacked.size, (const char *)unpacked.data);
  }
  MODULE_CALL(Compression, Buffer, Free, (&unpacked));
  MODULE_CALL(Compression, Buffer, Free, (&packed));
  return status == STATUS_CONST(SUCCESS) ? 0 : 1;
}
