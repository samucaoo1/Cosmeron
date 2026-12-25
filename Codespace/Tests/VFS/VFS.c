#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/Test/Test.h"
#include "../../Cosmeron/Modules/VFS/VFS.h"

#include <stdio.h>
#include <string.h>

static void CaseMemoryAndOverlay(MODULE_TYPE(Test, Context) *ctx,
                                 void *context) {
  (void)context;
  MODULE_TYPE(VFS, FileSystem) fs;
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(VFS, FileSystem, Create)(&fs));

  MODULE_TYPE(VFS, MemoryMount) base;
  MODULE_TYPE(VFS, MemoryMount) overlay;
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(VFS, MemoryMount, Create)(&base, 8U));
  TEST_EXPECT_STATUS_OK(ctx,
                        MODULE_FUNC(VFS, MemoryMount, Create)(&overlay, 8U));

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, MemoryMount, AddFile)(&base, "/a.txt", "base", 4U));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, MemoryMount, AddFile)(&base, "/b.txt", "only-base",
                                                  9U));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(VFS, MemoryMount, AddFile)(
                                 &overlay, "/a.txt", "override", 8U));

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, FileSystem, Mount)(
               &fs, "/", MODULE_FUNC(VFS, MemoryMount, Backend)(&base), 0,
               (uint32_t)MODULE_CONST(VFS, MountFlags, READ_ONLY)));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, FileSystem, Mount)(
               &fs, "/", MODULE_FUNC(VFS, MemoryMount, Backend)(&overlay), 10,
               (uint32_t)MODULE_CONST(VFS, MountFlags, NONE)));

  /* Path traversal blocked */
  uint8_t *buf = NULL;
  size_t sz = 0U;
  TEST_EXPECT_EQ_U64(
      ctx, MODULE_FUNC(VFS, FileSystem, ReadAll)(&fs, "/../etc/passwd", &buf,
                                                 &sz),
      STATUS_CONST(INVALID_SEQUENCE));

  /* Overlay wins for /a.txt, base serves /b.txt */
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, FileSystem, ReadAll)(&fs, "/a.txt", &buf, &sz));
  TEST_EXPECT_EQ_U64(ctx, sz, 8U);
  TEST_EXPECT_TRUE(ctx, memcmp(buf, "override", 8U) == 0);
  MODULE_IFUNC(VFS, FreeBytes)(buf);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, FileSystem, ReadAll)(&fs, "/b.txt", &buf, &sz));
  TEST_EXPECT_EQ_U64(ctx, sz, 9U);
  TEST_EXPECT_TRUE(ctx, memcmp(buf, "only-base", 9U) == 0);
  MODULE_IFUNC(VFS, FreeBytes)(buf);

  /* Write through overlay */
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, FileSystem, WriteAll)(&fs, "/new.txt", "hi", 2U));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(VFS, FileSystem, Exists)(&fs, "/new.txt"));

  /* ListDir */
  MODULE_TYPE(VFS, DirIterator) iter;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, FileSystem, ListDir)(&fs, "/", &iter));
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(VFS, DirIterator, Count)(&iter) >= 2U);
  MODULE_FUNC(VFS, DirIterator, Destroy)(&iter);

  MODULE_FUNC(VFS, MemoryMount, Destroy)(&overlay);
  MODULE_FUNC(VFS, MemoryMount, Destroy)(&base);
  MODULE_FUNC(VFS, FileSystem, Destroy)(&fs);
}

static void CaseArchives(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  MODULE_TYPE(VFS, FileSystem) fs;
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(VFS, FileSystem, Create)(&fs));

  /* Pak */
  const char *paths[] = {"/hello.txt", "/dir/num.bin"};
  const void *datas[] = {"pak-world", "\x01\x02\x03"};
  const size_t sizes[] = {9U, 3U};
  uint8_t pakBuf[512];
  size_t pakLen = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, PakBuilder, Build)(paths, datas, sizes, 2U, pakBuf,
                                               sizeof(pakBuf), &pakLen));
  MODULE_TYPE(VFS, PakMount) pak;
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(VFS, PakMount, Open)(&pak, pakBuf,
                                                              pakLen));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, FileSystem, Mount)(
               &fs, "/pak", MODULE_FUNC(VFS, PakMount, Backend)(&pak), 0,
               (uint32_t)MODULE_CONST(VFS, MountFlags, READ_ONLY)));
  uint8_t *out = NULL;
  size_t outSz = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, FileSystem, ReadAll)(&fs, "/pak/hello.txt", &out,
                                                 &outSz));
  TEST_EXPECT_EQ_U64(ctx, outSz, 9U);
  TEST_EXPECT_TRUE(ctx, memcmp(out, "pak-world", 9U) == 0);
  MODULE_IFUNC(VFS, FreeBytes)(out);

  /* Zip */
  MODULE_TYPE(Compression, ZipWriter) zw;
  memset(&zw, 0, sizeof(zw));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Compression, ZipWriter, Create)(&zw));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Compression, ZipWriter, Add)(&zw, "zip.txt", "zip-data",
                                                  8U, 0));
  MODULE_TYPE(Compression, Buffer) zbuf;
  memset(&zbuf, 0, sizeof(zbuf));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Compression, ZipWriter, Finish)(&zw, &zbuf));
  MODULE_TYPE(VFS, ZipMount) zip;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, ZipMount, Open)(&zip, zbuf.data, zbuf.size));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, FileSystem, Mount)(
               &fs, "/zip", MODULE_FUNC(VFS, ZipMount, Backend)(&zip), 0,
               (uint32_t)MODULE_CONST(VFS, MountFlags, READ_ONLY)));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, FileSystem, ReadAll)(&fs, "/zip/zip.txt", &out,
                                                 &outSz));
  TEST_EXPECT_EQ_U64(ctx, outSz, 8U);
  TEST_EXPECT_TRUE(ctx, memcmp(out, "zip-data", 8U) == 0);
  MODULE_IFUNC(VFS, FreeBytes)(out);
  MODULE_FUNC(VFS, ZipMount, Close)(&zip);
  MODULE_FUNC(Compression, Buffer, Free)(&zbuf);

  /* Tar (minimal USTAR header + 512-byte padded payload + 2 zero blocks) */
  uint8_t tarBuf[2048];
  memset(tarBuf, 0, sizeof(tarBuf));
  memcpy(tarBuf, "tar.txt", 7U);
  memcpy(tarBuf + 124, "00000000010", 11U); /* octal 8 */
  tarBuf[156] = '0';
  memcpy(tarBuf + 257, "ustar", 5U);
  memcpy(tarBuf + 512, "tar-body", 8U);
  MODULE_TYPE(VFS, TarMount) tar;
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(VFS, TarMount, Open)(&tar, tarBuf,
                                                              sizeof(tarBuf)));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, FileSystem, Mount)(
               &fs, "/tar", MODULE_FUNC(VFS, TarMount, Backend)(&tar), 0,
               (uint32_t)MODULE_CONST(VFS, MountFlags, READ_ONLY)));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(VFS, FileSystem, ReadAll)(&fs, "/tar/tar.txt", &out,
                                                 &outSz));
  TEST_EXPECT_EQ_U64(ctx, outSz, 8U);
  TEST_EXPECT_TRUE(ctx, memcmp(out, "tar-body", 8U) == 0);
  MODULE_IFUNC(VFS, FreeBytes)(out);
  MODULE_FUNC(VFS, TarMount, Close)(&tar);

  MODULE_FUNC(VFS, PakMount, Close)(&pak);
  MODULE_FUNC(VFS, FileSystem, Destroy)(&fs);
}

int main(void) {
  MODULE_TYPE(Test, Suite) suite;
  memset(&suite, 0, sizeof(suite));
  if (MODULE_FUNC(Test, Suite, Create)(&suite, "VFS") !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "MemoryAndOverlay",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseMemoryAndOverlay, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "Archives", DELEGATE_FUNC(TestCaseFn_Bind)(CaseArchives, NULL));

  MODULE_TYPE(Test, Runner) runner;
  memset(&runner, 0, sizeof(runner));
  if (MODULE_FUNC(Test, Runner, Create)(&runner) != STATUS_CONST(SUCCESS)) {
    MODULE_FUNC(Test, Suite, Destroy)(&suite);
    return 1;
  }
  (void)MODULE_FUNC(Test, Runner, AddSuite)(&runner, &suite);
  MODULE_TYPE(Test, RunnerOptions) opts;
  memset(&opts, 0, sizeof(opts));
  opts.format = MODULE_CONST(Test, OutputFormat, PRETTY);
  MODULE_TYPE(Test, RunSummary) summary;
  memset(&summary, 0, sizeof(summary));
  OPSTATUS st = MODULE_FUNC(Test, Runner, Run)(&runner, &opts, &summary);
  MODULE_FUNC(Test, Runner, Destroy)(&runner);
  MODULE_FUNC(Test, Suite, Destroy)(&suite);
  return (st == STATUS_CONST(SUCCESS) && summary.failed == 0U) ? 0 : 1;
}
