# File

The **File** module provides a complete zero-dependency C11 filesystem and I/O layer, covering path manipulation and `Text_TView8` slicing, sequential and positional streams, entry metadata and symbolic links, directory iteration and recursive removal, atomic content I/O integrated with `Core/Memory` allocators, memory-mapped files (`MMap`), and reactive filesystem event watching (`Watcher`) across Linux, Windows, macOS/BSD, and WASI/WASM.

## Headers

~~~c
#include "Cosmeron/Modules/File/File.h"
~~~

The umbrella header includes all 7 subcomponents:

- `Modules/File/Path/Path.h`
- `Modules/File/Stream/Stream.h`
- `Modules/File/Codex/Codex.h`
- `Modules/File/Entry/Entry.h`
- `Modules/File/Directory/Directory.h`
- `Modules/File/Content/Content.h`
- `Modules/File/MMap/MMap.h`
- `Modules/File/Watch/Watch.h`

---

# Overview

| Subcomponent | DSL Entities | Responsibility |
| --- | --- | --- |
| `Path` | `PACKAGE(Path)` + `SPACE(View)` | `Join`, `Normalize`, `Parent`, `Name`, `Extension`, `IsAbsolute`, `Resolve`, `TempDir`, `CurrentDir`, and zero-copy `Text_TView8` helpers (`Name`, `Extension`, `Stem`, `Parent`, `IsAbsolute`). |
| `Stream` | `OBJECT(Stream)` | `Open`, `Close`, `Read`, `ReadAll`, `ReadAt`, `Write`, `WriteAll`, `WriteAt`, `Seek`, `Tell`, `Size`, `Truncate`, `Flush`, `Sync`, `Lock`, `Unlock`, `IsOpen`, `Flags`. |
| `Codex` | `OBJECT(Codex)` | Cosmeron's buffered `FILE *` equivalent: `Open`/`OpenWithBuffer`, `Attach`/`AttachWithBuffer`, `SetBufferMode` (`FULL`/`LINE`/`NONE`), `Read`, `ReadAll`, `ReadByte`, `PeekByte`, `ReadLine`, `Write`, `WriteAll`, `WriteByte`, `WriteString`, `WriteLine`, `Flush`, `Sync`, `Seek`, `Tell`, `Size`, `IsOpen`, `IsEOF`. |
| `Entry` | `STRUCT(Info)`, `STRUCT(DirEntry)`, `PACKAGE(Entry)` | `Info` (with `Chrono_TInstant` timestamps), `Exists`, `Copy`, `Move`, `Remove`, `CreateSymlink`, `ReadLink`. |
| `Directory` | `OBJECT(DirectoryIterator)`, `PACKAGE(Directory)` | `Create`, `CreateAll`, `Remove`, `RemoveAll`, and `DirectoryIterator` (`Open`, `Next`, `Close`, `IsOpen`). |
| `Content` | `PACKAGE(Content)` | `VARIANT(Load, ...)` (`Load`, `LoadWithAllocator`, `LoadText`, `LoadTextWithAllocator`), `Save`, `Append`, `SaveAtomic`. |
| `MMap` | `OBJECT(MMap)` | Memory-mapped files (`Open`, `OpenStream`, `Close`, `Sync`, `SyncRange`, `Lock`, `LockRange`, `Unlock`, `UnlockRange`, `Data`, `Size`, `Offset`, `IsMapped`, `IsWritable`). |
| `Watch` | `STRUCT(WatchEvent)`, `OBJECT(Watcher)` | `Start`, `Stop`, `Add`, `Remove`, `Poll` (buffered cursor with zero event loss), `Dispatch`, `EVENT_PROCEDURE(Changed)`, `IsRunning`, `WatchCount`. Native backends on Linux (`inotify`), Windows (`ReadDirectoryChangesW`), and macOS/BSD (`kqueue`). |

`FunctionTable` emission can be disabled globally via `FILE_DISABLE_FUNCTION_TABLE` or per target via `FILE_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Quick Reference

## `Path`

~~~c
char path[256];
size_t required = 0U;
OPSTATUS status = MODULE_CALL(File, Path, Join, ("/var/log", "app.log", path, sizeof(path), &required));
~~~

- **`TempDir` / `CurrentDir`:** query `GetTempPathW` / `GetCurrentDirectoryW` on Windows and `TMPDIR` (falling back to `/tmp`) / `getcwd` on POSIX.

## `Stream`

~~~c
MODULE_TYPE(File, Stream) stream = {0};
uint32_t flags = MODULE_CONST(File, OpenFlag, READ) |
                 MODULE_CONST(File, OpenFlag, WRITE) |
                 MODULE_CONST(File, OpenFlag, CREATE);
if (MODULE_FUNC(File, Stream, Open)(&stream, "data.bin", flags) == STATUS_CONST(SUCCESS)) {
  /* ReadAt / WriteAt do not modify the current cursor (Tell); Lock/Unlock guard concurrent access */
  MODULE_CALL(File, Stream, Close, (&stream));
}
~~~

## `Entry` & `Directory`

- `Entry_Info(path, followLinks, &outInfo)` populates `kind` (`File_Kind_*`), `size`, and `modified`/`accessed` (`Chrono_TInstant`).
- `Entry_CreateSymlink` / `Entry_ReadLink` manage symbolic links (POSIX and Win32).
- `Directory_RemoveAll(path)` removes directory trees recursively without following symbolic links.

## `Content`

- `Content_Load` / `Content_LoadText` use `Memory_Allocator_Default()`.
- `Content_LoadWithAllocator` / `Content_LoadTextWithAllocator` accept any `Memory_TAllocator` (e.g. `Memory_TArena`).
- `Content_SaveAtomic` writes to an exclusive temporary file, calls `Sync`, and atomically moves it to the destination.

## `MMap` & `Watcher`

- `MMap` supports arbitrary offsets (internally aligned to OS page size on POSIX or allocation granularity on Windows) and returns `STATUS_CONST(NOT_SUPPORTED)` on WASI/WASM.
- `Watcher_Poll` drains batched kernel events using an internal cursor so no events are dropped when `maxEvents` is smaller than the pending batch, returning `STATUS_CONST(NOT_SUPPORTED)` where no native backend exists. `Watcher_Dispatch` polls and emits `EVENT_PROCEDURE(Changed)` (`Changed_Subscribe` / `Changed_Unsubscribe`).
