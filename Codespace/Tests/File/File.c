#include "../../Cosmeron/Modules/File/File.h"
#include "../../Cosmeron/Core/Memory/Arena.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#if OS_WINDOWS
#include <windows.h>
#else
#include <unistd.h>
#endif

static char g_testRoot[512];

static void InitTestRoot(void) {
  char tmpDir[384];
  size_t req = 0U;
  assert(MODULE_CALL(File, Path, TempDir, (tmpDir, sizeof(tmpDir), &req)) ==
         STATUS_CONST(SUCCESS));

  unsigned long pid = 0UL;
#if OS_WINDOWS
  pid = (unsigned long)GetCurrentProcessId();
#elif !OS_WASI
  pid = (unsigned long)getpid();
#endif

  char leaf[64];
  snprintf(leaf, sizeof(leaf), "cosmeron_file_test_%lu", pid);
  assert(MODULE_CALL(File, Path, Join,
                     (tmpDir, leaf, g_testRoot, sizeof(g_testRoot), &req)) ==
         STATUS_CONST(SUCCESS));
  (void)MODULE_CALL(File, Directory, RemoveAll, (g_testRoot));
  assert(MODULE_CALL(File, Directory, CreateAll, (g_testRoot)) ==
         STATUS_CONST(SUCCESS));
}

static void JoinTestPath(const char *rel, char *out, size_t cap) {
  size_t req = 0U;
  assert(MODULE_CALL(File, Path, Join, (g_testRoot, rel, out, cap, &req)) ==
         STATUS_CONST(SUCCESS));
}

static void TestPath(void) {
  char buf[512];
  size_t req = 0U;

  assert(MODULE_CALL(File, Path, Join,
                     ("/var/log", "app.log", buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "/var/log/app.log") == 0);
  assert(req == strlen("/var/log/app.log") + 1U);

  assert(MODULE_CALL(File, Path, Join,
                     ("/var/log/", "/etc/hosts", buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "/etc/hosts") == 0);

  assert(MODULE_CALL(File, Path, Join,
                     ("/var", "a", buf, 2U, &req)) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(req == strlen("/var/a") + 1U);

  assert(MODULE_CALL(File, Path, Normalize,
                     ("/a//./b/../c/", buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "/a/b/../c") == 0);

  assert(MODULE_CALL(File, Path, Parent,
                     ("/a/b/c.txt", buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "/a/b") == 0);

  /* Edge cases: ".", "..", "/", "", NULL */
  assert(MODULE_CALL(File, Path, Normalize, (".", buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buf, ".") == 0);
  assert(MODULE_CALL(File, Path, Normalize, ("", buf, sizeof(buf), &req)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(File, Path, Normalize, (NULL, buf, sizeof(buf), &req)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(File, Path, Parent, ("/", buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buf, "/") == 0);
  assert(MODULE_CALL(File, Path, Parent, ("file.txt", buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buf, ".") == 0);
  assert(strcmp(MODULE_FUNC(File, Path, Extension)("/a/b/.."), "") == 0);
  assert(MODULE_FUNC(File, Path, Name)(NULL) == NULL);
  assert(!MODULE_FUNC(File, Path, IsAbsolute)(NULL));
  assert(!MODULE_FUNC(File, Path, IsAbsolute)(""));

  assert(strcmp(MODULE_FUNC(File, Path, Name)("/a/b/c.tar.gz"),
                "c.tar.gz") == 0);
  assert(strcmp(MODULE_FUNC(File, Path, Extension)("/a/b/c.tar.gz"),
                ".gz") == 0);
  assert(strcmp(MODULE_FUNC(File, Path, Extension)("/a/b/.hidden"), "") == 0);
  assert(MODULE_FUNC(File, Path, IsAbsolute)("/a/b"));
  assert(!MODULE_FUNC(File, Path, IsAbsolute)("a/b"));

  MODULE_TYPE(Text, View8) v =
      MODULE_FUNC(Text, View8, FromCStr)("/dir/sub/archive.tar.gz");
  MODULE_TYPE(Text, View8) vName = MODULE_FUNC(File, Path, View_Name)(v);
  MODULE_TYPE(Text, View8) vExt = MODULE_FUNC(File, Path, View_Extension)(v);
  MODULE_TYPE(Text, View8) vStem = MODULE_FUNC(File, Path, View_Stem)(v);
  MODULE_TYPE(Text, View8) vParent = MODULE_FUNC(File, Path, View_Parent)(v);
  assert(MODULE_FUNC(Text, View8, EqualCStr)(vName, "archive.tar.gz"));
  assert(MODULE_FUNC(Text, View8, EqualCStr)(vExt, ".gz"));
  assert(MODULE_FUNC(Text, View8, EqualCStr)(vStem, "archive.tar"));
  assert(MODULE_FUNC(Text, View8, EqualCStr)(vParent, "/dir/sub"));
  assert(MODULE_FUNC(File, Path, View_IsAbsolute)(v));

  assert(MODULE_CALL(File, Path, Resolve, (g_testRoot, buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strlen(buf) > 0U);

  assert(MODULE_CALL(File, Path, TempDir, (buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strlen(buf) > 0U);

  assert(MODULE_CALL(File, Path, CurrentDir, (buf, sizeof(buf), &req)) ==
         STATUS_CONST(SUCCESS));
  assert(strlen(buf) > 0U);
}

static void TestStream(void) {
  char path[512];
  JoinTestPath("stream.bin", path, sizeof(path));

  MODULE_TYPE(File, Stream) stream = {0};
  assert(!MODULE_FUNC(File, Stream, IsOpen)(&stream));

  /* Invalid flag combinations */
  assert(MODULE_FUNC(File, Stream, Open)(&stream, path, 0U) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(File, Stream, Open)(
             &stream, path,
             (uint32_t)MODULE_CONST(File, OpenFlag, READ) |
                 (uint32_t)MODULE_CONST(File, OpenFlag, TRUNCATE)) ==
         STATUS_CONST(INVALID_ARGUMENT));

  uint32_t rwFlags = (uint32_t)MODULE_CONST(File, OpenFlag, READ) |
                     (uint32_t)MODULE_CONST(File, OpenFlag, WRITE) |
                     (uint32_t)MODULE_CONST(File, OpenFlag, CREATE) |
                     (uint32_t)MODULE_CONST(File, OpenFlag, TRUNCATE);
  assert(MODULE_FUNC(File, Stream, Open)(&stream, path, rwFlags) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Stream, IsOpen, (&stream)));
  assert(MODULE_CALL(File, Stream, Flags, (&stream)) == rwFlags);

  /* Opening an already-open stream returns BUSY */
  assert(MODULE_CALL(File, Stream, Open, (&stream, path, rwFlags)) ==
         STATUS_CONST(BUSY));

  const char payload[] = "Hello, Cosmeron File!";
  assert(MODULE_CALL(File, Stream, WriteAll,
                     (&stream, payload, sizeof(payload) - 1U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Stream, Flush, (&stream)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Stream, Sync, (&stream)) == STATUS_CONST(SUCCESS));

  uint64_t size = 0U;
  assert(MODULE_CALL(File, Stream, Size, (&stream, &size)) ==
         STATUS_CONST(SUCCESS));
  assert(size == sizeof(payload) - 1U);

  uint64_t pos = 0U;
  assert(MODULE_CALL(File, Stream, Tell, (&stream, &pos)) ==
         STATUS_CONST(SUCCESS));
  assert(pos == sizeof(payload) - 1U);

  /* Positional ReadAt and WriteAt must not alter cursor */
  char posBuf[16] = {0};
  size_t posCount = 0U;
  assert(MODULE_CALL(File, Stream, ReadAt,
                     (&stream, 7U, posBuf, 8U, &posCount)) ==
         STATUS_CONST(SUCCESS));
  assert(posCount == 8U);
  assert(memcmp(posBuf, "Cosmeron", 8U) == 0);
  uint64_t posAfterReadAt = 0U;
  assert(MODULE_CALL(File, Stream, Tell, (&stream, &posAfterReadAt)) ==
         STATUS_CONST(SUCCESS));
  assert(posAfterReadAt == pos);

  size_t posWritten = 0U;
  assert(MODULE_CALL(File, Stream, WriteAt,
                     (&stream, 0U, "Jello", 5U, &posWritten)) ==
         STATUS_CONST(SUCCESS));
  assert(posWritten == 5U);
  uint64_t posAfterWriteAt = 0U;
  assert(MODULE_CALL(File, Stream, Tell, (&stream, &posAfterWriteAt)) ==
         STATUS_CONST(SUCCESS));
  assert(posAfterWriteAt == pos);

  assert(MODULE_CALL(File, Stream, Seek,
                     (&stream, 0, MODULE_CONST(File, SeekOrigin, BEGIN))) ==
         STATUS_CONST(SUCCESS));
  char readBuf[64] = {0};
  size_t bytesRead = 0U;
  assert(MODULE_CALL(File, Stream, ReadAll,
                     (&stream, readBuf, 15U, &bytesRead)) ==
         STATUS_CONST(SUCCESS));
  assert(bytesRead == 15U);
  assert(memcmp(readBuf, "Jello, Cosmeron", 15U) == 0);

  assert(MODULE_CALL(File, Stream, Truncate, (&stream, 5U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Stream, Size, (&stream, &size)) ==
         STATUS_CONST(SUCCESS));
  assert(size == 5U);

  /* File locking: invalid modes and valid shared/exclusive locks */
  assert(MODULE_CALL(File, Stream, Lock, (&stream, 0U)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(File, Stream, Lock,
                     (&stream,
                      (uint32_t)MODULE_CONST(File, LockMode, SHARED) |
                          (uint32_t)MODULE_CONST(File, LockMode, EXCLUSIVE))) ==
         STATUS_CONST(INVALID_ARGUMENT));
#if !OS_WASI
  assert(MODULE_CALL(File, Stream, Lock,
                     (&stream,
                      (uint32_t)MODULE_CONST(File, LockMode, SHARED) |
                          (uint32_t)MODULE_CONST(File, LockMode, NON_BLOCKING))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Stream, Unlock, (&stream)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Stream, Lock,
                     (&stream,
                      (uint32_t)MODULE_CONST(File, LockMode, EXCLUSIVE) |
                          (uint32_t)MODULE_CONST(File, LockMode, NON_BLOCKING))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Stream, Unlock, (&stream)) ==
         STATUS_CONST(SUCCESS));
#endif

  assert(MODULE_CALL(File, Stream, Close, (&stream)) == STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(File, Stream, IsOpen, (&stream)));

  /* Exclusive open must fail when file already exists */
  assert(MODULE_FUNC(File, Stream, Open)(
             &stream, path,
             (uint32_t)MODULE_CONST(File, OpenFlag, WRITE) |
                 (uint32_t)MODULE_CONST(File, OpenFlag, CREATE) |
                 (uint32_t)MODULE_CONST(File, OpenFlag, EXCLUSIVE)) ==
         STATUS_CONST(ALREADY_EXISTS));

  assert(MODULE_CALL(File, Entry, Remove, (path)) == STATUS_CONST(SUCCESS));
}

static void TestEntryAndDirectory(void) {
  char nestedDir[512];
  char subDir[512];
  char fileA[512];
  char fileB[512];
  char fileC[512];
  char linkPath[512];
  JoinTestPath("nested", nestedDir, sizeof(nestedDir));
  JoinTestPath("nested/sub", subDir, sizeof(subDir));
  JoinTestPath("nested/sub/a.txt", fileA, sizeof(fileA));
  JoinTestPath("nested/sub/b.txt", fileB, sizeof(fileB));
  JoinTestPath("nested/sub/c.txt", fileC, sizeof(fileC));
  JoinTestPath("nested/sub/link.txt", linkPath, sizeof(linkPath));

  assert(MODULE_CALL(File, Directory, CreateAll, (subDir)) ==
         STATUS_CONST(SUCCESS));

  const char msg[] = "entry-data";
  assert(MODULE_CALL(File, Content, Save, (fileA, msg, sizeof(msg) - 1U)) ==
         STATUS_CONST(SUCCESS));

  bool exists = false;
  assert(MODULE_CALL(File, Entry, Exists, (fileA, &exists)) ==
         STATUS_CONST(SUCCESS));
  assert(exists);

  MODULE_TYPE(File, Info) info = {0};
  assert(MODULE_CALL(File, Entry, Info, (fileA, true, &info)) ==
         STATUS_CONST(SUCCESS));
  assert(info.kind == MODULE_CONST(File, Kind, REGULAR));
  assert(info.size == sizeof(msg) - 1U);
  assert((info.available &
          (uint32_t)MODULE_CONST(File, InfoFlag, MODIFIED)) != 0U);
  assert(info.modified.seconds > 0);

  /* Self-copy must be rejected */
  assert(MODULE_CALL(File, Entry, Copy, (fileA, fileA, true)) ==
         STATUS_CONST(INVALID_ARGUMENT));

  assert(MODULE_CALL(File, Entry, Copy, (fileA, fileB, false)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Entry, Copy, (fileA, fileB, false)) ==
         STATUS_CONST(ALREADY_EXISTS));
  assert(MODULE_CALL(File, Entry, Copy, (fileA, fileB, true)) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(File, Entry, Move, (fileB, fileC, false)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Entry, Exists, (fileB, &exists)) ==
         STATUS_CONST(SUCCESS));
  assert(!exists);
  assert(MODULE_CALL(File, Entry, Exists, (fileC, &exists)) ==
         STATUS_CONST(SUCCESS));
  assert(exists);

#if !OS_WASI
  /* Symlink create, Info(followLinks=false), ReadLink */
  OPSTATUS symStatus =
      MODULE_CALL(File, Entry, CreateSymlink, (fileA, linkPath));
  if (symStatus == STATUS_CONST(SUCCESS)) {
    MODULE_TYPE(File, Info) linkInfo = {0};
    assert(MODULE_CALL(File, Entry, Info, (linkPath, false, &linkInfo)) ==
           STATUS_CONST(SUCCESS));
    assert(linkInfo.kind == MODULE_CONST(File, Kind, LINK));

    char targetBuf[512];
    size_t targetReq = 0U;
    assert(MODULE_CALL(File, Entry, ReadLink,
                       (linkPath, targetBuf, sizeof(targetBuf), &targetReq)) ==
           STATUS_CONST(SUCCESS));
    assert(strcmp(targetBuf, fileA) == 0);
  }
#endif

  /* DirectoryIterator */
  MODULE_TYPE(File, DirectoryIterator) iter = {0};
  assert(MODULE_FUNC(File, DirectoryIterator, Open)(&iter, subDir) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, DirectoryIterator, IsOpen, (&iter)));

  size_t count = 0U;
  bool seenA = false;
  bool seenC = false;
  for (;;) {
    MODULE_TYPE(File, DirEntry) entry = {0};
    bool found = false;
    assert(MODULE_CALL(File, DirectoryIterator, Next,
                       (&iter, &entry, &found)) == STATUS_CONST(SUCCESS));
    if (!found) {
      break;
    }
    assert(strcmp(entry.name, ".") != 0 && strcmp(entry.name, "..") != 0);
    if (strcmp(entry.name, "a.txt") == 0) {
      seenA = true;
      assert(entry.kind == MODULE_CONST(File, Kind, REGULAR));
    } else if (strcmp(entry.name, "c.txt") == 0) {
      seenC = true;
      assert(entry.kind == MODULE_CONST(File, Kind, REGULAR));
    }
    count++;
  }
  assert(count >= 2U && seenA && seenC);
  assert(MODULE_CALL(File, DirectoryIterator, Close, (&iter)) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(File, DirectoryIterator, IsOpen, (&iter)));

  /* Recursive RemoveAll */
  assert(MODULE_CALL(File, Directory, RemoveAll, (nestedDir)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Entry, Exists, (nestedDir, &exists)) ==
         STATUS_CONST(SUCCESS));
  assert(!exists);
}

static void TestContent(void) {
  char path[512];
  JoinTestPath("content.txt", path, sizeof(path));

  assert(MODULE_CALL(File, Content, Save, (path, "alpha", 5U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Content, Append, (path, "-beta", 5U)) ==
         STATUS_CONST(SUCCESS));

  char *text = NULL;
  size_t textSize = 0U;
  assert(MODULE_CALL(File, Content, LoadText, (path, &text, &textSize)) ==
         STATUS_CONST(SUCCESS));
  assert(textSize == 10U);
  assert(strcmp(text, "alpha-beta") == 0);
  assert(MODULE_FUNC(Memory, Alloc, Free)(&text) == STATUS_CONST(SUCCESS));

  /* SaveAtomic */
  assert(MODULE_CALL(File, Content, SaveAtomic, (path, "atomic-ok", 9U)) ==
         STATUS_CONST(SUCCESS));

  /* Load with Arena allocator */
  MODULE_TYPE(Memory, Arena) arena = {0};
  assert(MODULE_FUNC(Memory, Arena, Create)(&arena, 4096U) ==
         STATUS_CONST(SUCCESS));
  MODULE_TYPE(Memory, Allocator) arenaAlloc = OBJECT_CALL_0(&arena, AsAllocator);

  void *rawData = NULL;
  size_t rawSize = 0U;
  assert(MODULE_CALL(File, Content, LoadWithAllocator,
                     (path, &arenaAlloc, &rawData, &rawSize)) ==
         STATUS_CONST(SUCCESS));
  assert(rawSize == 9U);
  assert(memcmp(rawData, "atomic-ok", 9U) == 0);

  char *arenaText = NULL;
  size_t arenaTextSize = 0U;
  assert(MODULE_CALL(File, Content, LoadTextWithAllocator,
                     (path, &arenaAlloc, &arenaText, &arenaTextSize)) ==
         STATUS_CONST(SUCCESS));
  assert(arenaTextSize == 9U);
  assert(strcmp(arenaText, "atomic-ok") == 0);

  assert(OBJECT_CALL_0(&arena, Destroy) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Entry, Remove, (path)) == STATUS_CONST(SUCCESS));
}

static void TestMMap(void) {
#if !OS_WASM
  char path[512];
  JoinTestPath("mmap.bin", path, sizeof(path));

  unsigned char initial[128];
  for (size_t i = 0U; i < sizeof(initial); ++i) {
    initial[i] = (unsigned char)i;
  }
  assert(MODULE_CALL(File, Content, Save, (path, initial, sizeof(initial))) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(File, MMap) map = {0};
  assert(!MODULE_FUNC(File, MMap, IsMapped)(&map));

  uint32_t rw = (uint32_t)MODULE_CONST(File, MMapProtection, READ_WRITE);
  assert(MODULE_FUNC(File, MMap, Open)(&map, path, rw, 16U, 64U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, MMap, IsMapped, (&map)));
  assert(MODULE_CALL(File, MMap, IsWritable, (&map)));
  assert(MODULE_CALL(File, MMap, Size, (&map)) == 64U);
  assert(MODULE_CALL(File, MMap, Offset, (&map)) == 16U);

  unsigned char *ptr =
      (unsigned char *)MODULE_CALL(File, MMap, Data, (&map));
  assert(ptr != NULL);
  assert(ptr[0] == 16U);
  assert(ptr[63] == 79U);

  ptr[0] = 0xAAU;
  assert(MODULE_CALL(File, MMap, SyncRange,
                     (&map, 0U, 16U,
                      (uint32_t)MODULE_CONST(File, MMapSync, SYNC))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, MMap, Sync,
                     (&map, (uint32_t)MODULE_CONST(File, MMapSync, SYNC))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, MMap, Close, (&map)) == STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(File, MMap, IsMapped, (&map)));

  /* Also test MMap_OpenStream read-only */
  MODULE_TYPE(File, Stream) stream = {0};
  assert(MODULE_FUNC(File, Stream, Open)(
             &stream, path, (uint32_t)MODULE_CONST(File, OpenFlag, READ)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(File, MMap, OpenStream)(
             &map, &stream,
             (uint32_t)MODULE_CONST(File, MMapProtection, READ), 0U, 0U) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(File, MMap, IsWritable, (&map)));
  assert(MODULE_CALL(File, MMap, Size, (&map)) == sizeof(initial));
  const unsigned char *roPtr =
      (const unsigned char *)MODULE_CALL(File, MMap, Data, (&map));
  assert(roPtr != NULL && roPtr[16] == 0xAAU);
  assert(MODULE_CALL(File, MMap, Close, (&map)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Stream, Close, (&stream)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(File, Entry, Remove, (path)) == STATUS_CONST(SUCCESS));
#endif
}

static void OnWatcherChanged(const MODULE_TYPE(File, WatchEvent) *event,
                             void *context) {
  uint32_t *mask = (uint32_t *)context;
  if (mask != NULL && event != NULL) {
    *mask |= event->events;
  }
}

static void TestWatcher(void) {
#if OS_LINUX || OS_WINDOWS || OS_MAC || OS_BSD
  char watchDir[512];
  char watchedFile[512];
  char renamedFile[512];
  JoinTestPath("watch_dir", watchDir, sizeof(watchDir));
  JoinTestPath("watch_dir/item.txt", watchedFile, sizeof(watchedFile));
  JoinTestPath("watch_dir/item_renamed.txt", renamedFile, sizeof(renamedFile));

  assert(MODULE_CALL(File, Directory, Create, (watchDir)) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(File, Watcher) watcher = {0};
  assert(!MODULE_FUNC(File, Watcher, IsRunning)(&watcher));
  assert(MODULE_FUNC(File, Watcher, Start)(&watcher) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Watcher, IsRunning, (&watcher)));

  int32_t watchId = -1;
  assert(MODULE_CALL(File, Watcher, Add,
                     (&watcher, watchDir,
                      (uint32_t)MODULE_CONST(File, WatchEventKind, ALL),
                      &watchId)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Watcher, WatchCount, (&watcher)) == 1U);

  /* Poll with short timeout when idle should return TIMEOUT */
  MODULE_TYPE(File, WatchEvent) singleEvent = {0};
  size_t evCount = 0U;
  assert(MODULE_CALL(File, Watcher, Poll,
                     (&watcher, &singleEvent, 1U, &evCount, 10)) ==
         STATUS_CONST(TIMEOUT));
  assert(evCount == 0U);

  /* Trigger multiple events (CREATED, MODIFIED, RENAMED, DELETED) and drain 1-by-1 */
  assert(MODULE_CALL(File, Content, Save, (watchedFile, "watch!", 6U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Content, Append, (watchedFile, "more", 4U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Entry, Move, (watchedFile, renamedFile, true)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Entry, Remove, (renamedFile)) ==
         STATUS_CONST(SUCCESS));

  uint32_t seenMask = 0U;
  for (int i = 0; i < 32; ++i) {
    OPSTATUS pollStatus = MODULE_CALL(File, Watcher, Poll,
                                      (&watcher, &singleEvent, 1U, &evCount, 200));
    if (pollStatus == STATUS_CONST(TIMEOUT)) {
      break;
    }
    assert(pollStatus == STATUS_CONST(SUCCESS));
    assert(evCount == 1U);
    assert(singleEvent.watchId == watchId);
    seenMask |= singleEvent.events;
  }
  assert(seenMask != (uint32_t)MODULE_CONST(File, WatchEventKind, NONE));

  /* Test reactive EVENT_PROCEDURE(Changed) + Dispatch */
  uint32_t reactiveMask = 0U;
  TDELEGATE(File_Watcher_Changed) changedDelegate =
      DELEGATE_FUNC(File_Watcher_Changed_Bind)(OnWatcherChanged, &reactiveMask);
  assert(MODULE_CALL(File, Watcher, Changed_Subscribe,
                     (&watcher, changedDelegate)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Content, Save, (watchedFile, "reactive", 8U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Watcher, Dispatch, (&watcher, 1000)) ==
         STATUS_CONST(SUCCESS));
  assert(reactiveMask != (uint32_t)MODULE_CONST(File, WatchEventKind, NONE));
  assert(MODULE_CALL(File, Watcher, Changed_Unsubscribe,
                     (&watcher, changedDelegate)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Entry, Remove, (watchedFile)) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(File, Watcher, Remove, (&watcher, watchId)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Watcher, WatchCount, (&watcher)) == 0U);
  assert(MODULE_CALL(File, Watcher, Stop, (&watcher)) == STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(File, Watcher, IsRunning, (&watcher)));

  assert(MODULE_CALL(File, Directory, RemoveAll, (watchDir)) ==
         STATUS_CONST(SUCCESS));
#endif
}

static void TestCodex(void) {
  char path[512];
  JoinTestPath("codex.txt", path, sizeof(path));

  uint32_t rwFlags = (uint32_t)MODULE_CONST(File, OpenFlag, READ) |
                     (uint32_t)MODULE_CONST(File, OpenFlag, WRITE) |
                     (uint32_t)MODULE_CONST(File, OpenFlag, CREATE) |
                     (uint32_t)MODULE_CONST(File, OpenFlag, TRUNCATE);

  MODULE_TYPE(File, Codex) codex = {0};
  assert(!MODULE_FUNC(File, Codex, IsOpen)(&codex));
  assert(MODULE_FUNC(File, Codex, Open)(&codex, path, rwFlags) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Codex, IsOpen, (&codex)));
  assert(MODULE_CALL(File, Codex, BufferMode, (&codex)) ==
         MODULE_CONST(File, BufferMode, FULL));

  /* Buffered writes + Tell/Size before Flush */
  assert(MODULE_CALL(File, Codex, WriteLine, (&codex, "first line")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Codex, WriteString, (&codex, "second\r\n")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Codex, WriteByte, (&codex, (uint8_t)'X')) ==
         STATUS_CONST(SUCCESS));

  uint64_t pos = 0U;
  uint64_t size = 0U;
  assert(MODULE_CALL(File, Codex, Tell, (&codex, &pos)) ==
         STATUS_CONST(SUCCESS));
  assert(pos == 20U); /* "first line\n" (11) + "second\r\n" (8) + "X" (1) */
  assert(MODULE_CALL(File, Codex, Size, (&codex, &size)) ==
         STATUS_CONST(SUCCESS));
  assert(size == 20U);

  /* Switch directly from Write to Seek + PeekByte + ReadLine */
  assert(MODULE_CALL(File, Codex, Seek,
                     (&codex, 0, MODULE_CONST(File, SeekOrigin, BEGIN))) ==
         STATUS_CONST(SUCCESS));
  uint8_t peek = 0U;
  bool found = false;
  assert(MODULE_CALL(File, Codex, PeekByte, (&codex, &peek, &found)) ==
         STATUS_CONST(SUCCESS));
  assert(found && peek == (uint8_t)'f');

  char line[64];
  size_t lineLen = 0U;
  assert(MODULE_CALL(File, Codex, ReadLine,
                     (&codex, line, sizeof(line), &lineLen, &found)) ==
         STATUS_CONST(SUCCESS));
  assert(found && lineLen == 10U && strcmp(line, "first line") == 0);

  /* Test ReadLine truncation (OUT_OF_RANGE) and remainder */
  char smallBuf[5];
  assert(MODULE_CALL(File, Codex, ReadLine,
                     (&codex, smallBuf, sizeof(smallBuf), &lineLen, &found)) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(found && lineLen == 4U && strcmp(smallBuf, "seco") == 0);

  assert(MODULE_CALL(File, Codex, ReadLine,
                     (&codex, line, sizeof(line), &lineLen, &found)) ==
         STATUS_CONST(SUCCESS));
  assert(found && lineLen == 2U && strcmp(line, "nd") == 0);

  uint8_t ch = 0U;
  assert(MODULE_CALL(File, Codex, ReadByte, (&codex, &ch, &found)) ==
         STATUS_CONST(SUCCESS));
  assert(found && ch == (uint8_t)'X');

  assert(MODULE_CALL(File, Codex, ReadLine,
                     (&codex, line, sizeof(line), &lineLen, &found)) ==
         STATUS_CONST(SUCCESS));
  assert(!found && lineLen == 0U);
  assert(MODULE_CALL(File, Codex, IsEOF, (&codex)));

  assert(MODULE_CALL(File, Codex, Sync, (&codex)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Codex, Close, (&codex)) == STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(File, Codex, IsOpen, (&codex)));

  /* OpenWithBuffer (zero-alloc stack buffer) + Line mode + AttachWithBuffer */
  uint8_t stackBuf[32];
  assert(MODULE_FUNC(File, Codex, OpenWithBuffer)(
             &codex, path, rwFlags, stackBuf, sizeof(stackBuf)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Codex, SetBufferMode,
                     (&codex, MODULE_CONST(File, BufferMode, LINE))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Codex, WriteLine, (&codex, "line-buffered")) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Codex, Close, (&codex)) == STATUS_CONST(SUCCESS));

  MODULE_TYPE(File, Stream) rawStream = {0};
  assert(MODULE_FUNC(File, Stream, Open)(
             &rawStream, path, (uint32_t)MODULE_CONST(File, OpenFlag, READ)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(File, Codex, AttachWithBuffer)(
             &codex, &rawStream, stackBuf, sizeof(stackBuf)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Codex, Stream, (&codex)) == &rawStream);
  assert(MODULE_CALL(File, Codex, ReadLine,
                     (&codex, line, sizeof(line), &lineLen, &found)) ==
         STATUS_CONST(SUCCESS));
  assert(found && strcmp(line, "line-buffered") == 0);
  assert(MODULE_CALL(File, Codex, Close, (&codex)) == STATUS_CONST(SUCCESS));
  /* Attach must NOT close the underlying Stream */
  assert(MODULE_CALL(File, Stream, IsOpen, (&rawStream)));
  assert(MODULE_CALL(File, Stream, Close, (&rawStream)) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(File, Entry, Remove, (path)) == STATUS_CONST(SUCCESS));
}

int main(void) {
  InitTestRoot();
  TestPath();
  TestStream();
  TestCodex();
  TestEntryAndDirectory();
  TestContent();
  TestMMap();
  TestWatcher();

  assert(MODULE_CALL(File, Directory, RemoveAll, (g_testRoot)) ==
         STATUS_CONST(SUCCESS));
  printf("File module tests passed.\n");
  return 0;
}
