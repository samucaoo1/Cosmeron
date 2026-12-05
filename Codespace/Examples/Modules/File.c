#include "../../Cosmeron/Modules/File/File.h"

#include <stdio.h>
#include <string.h>

static void OnWatchChanged(const MODULE_TYPE(File, WatchEvent) *event,
                           void *context) {
  size_t *counter = (size_t *)context;
  if (counter != NULL && event != NULL) {
    (*counter)++;
  }
  printf("Watch event: id=%d mask=0x%X name=%s\n",
         event ? event->watchId : -1, event ? event->events : 0U,
         (event && event->name[0] != '\0') ? event->name : "<self>");
}

int main(void) {
  char tmpDir[256];
  char workDir[384];
  char filePath[512];
  size_t req = 0U;

  if (MODULE_CALL(File, Path, TempDir, (tmpDir, sizeof(tmpDir), &req)) !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }
  if (MODULE_CALL(File, Path, Join,
                  (tmpDir, "cosmeron_file_example", workDir, sizeof(workDir),
                   &req)) != STATUS_CONST(SUCCESS)) {
    return 1;
  }
  (void)MODULE_CALL(File, Directory, RemoveAll, (workDir));
  if (MODULE_CALL(File, Directory, CreateAll, (workDir)) !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }
  if (MODULE_CALL(File, Path, Join,
                  (workDir, "notes.txt", filePath, sizeof(filePath), &req)) !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }

  /* 1. Reactive Watcher (subscribe + dispatch) */
  MODULE_TYPE(File, Watcher) watcher = {0};
  size_t eventCount = 0U;
#if OS_LINUX || OS_WINDOWS || OS_MAC || OS_BSD
  if (MODULE_FUNC(File, Watcher, Start)(&watcher) == STATUS_CONST(SUCCESS)) {
    int32_t watchId = -1;
    (void)MODULE_CALL(File, Watcher, Add,
                      (&watcher, workDir,
                       (uint32_t)MODULE_CONST(File, WatchEventKind, ALL),
                       &watchId));
    TDELEGATE(File_Watcher_Changed) cb =
        DELEGATE_FUNC(File_Watcher_Changed_Bind)(OnWatchChanged, &eventCount);
    (void)MODULE_CALL(File, Watcher, Changed_Subscribe, (&watcher, cb));
  }
#endif

  /* 2. Atomic save + Stream Lock + ReadAt */
  const char *msg = "Cosmeron File Example";
  if (MODULE_CALL(File, Content, SaveAtomic, (filePath, msg, strlen(msg))) !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }

  MODULE_TYPE(File, Stream) stream = {0};
  uint32_t rwFlags = (uint32_t)MODULE_CONST(File, OpenFlag, READ) |
                     (uint32_t)MODULE_CONST(File, OpenFlag, WRITE);
  if (MODULE_FUNC(File, Stream, Open)(&stream, filePath, rwFlags) ==
      STATUS_CONST(SUCCESS)) {
    (void)MODULE_CALL(File, Stream, Lock,
                      (&stream,
                       (uint32_t)MODULE_CONST(File, LockMode, EXCLUSIVE) |
                           (uint32_t)MODULE_CONST(File, LockMode, NON_BLOCKING)));
    char slice[8] = {0};
    size_t n = 0U;
    if (MODULE_CALL(File, Stream, ReadAt, (&stream, 9U, slice, 4U, &n)) ==
        STATUS_CONST(SUCCESS)) {
      printf("ReadAt(9, 4): %.*s\n", (int)n, slice);
    }
    (void)MODULE_CALL(File, Stream, Unlock, (&stream));
    (void)MODULE_CALL(File, Stream, Close, (&stream));
  }

#if OS_LINUX || OS_WINDOWS || OS_MAC || OS_BSD
  if (MODULE_CALL(File, Watcher, IsRunning, (&watcher))) {
    (void)MODULE_CALL(File, Watcher, Dispatch, (&watcher, 200));
    printf("Dispatched events: %zu\n", eventCount);
    (void)MODULE_CALL(File, Watcher, Stop, (&watcher));
  }
#endif

  (void)MODULE_CALL(File, Directory, RemoveAll, (workDir));
  return 0;
}
