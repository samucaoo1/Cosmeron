# File

El módulo **File** proporciona una capa completa de sistema de archivos y E/S en C11 sin dependencias externas, cubriendo manipulación de rutas y `Text_TView8`, streams secuenciales y posicionales, metadatos y enlaces simbólicos, iteración y eliminación recursiva de directorios, lectura/escritura atómica integrada con asignadores de `Core/Memory`, mapeo en memoria (`MMap`) y monitoreo reactivo de eventos del sistema de archivos (`Watcher`) para Linux, Windows, macOS/BSD y WASI/WASM.

## Cabeceras

~~~c
#include "Cosmeron/Modules/File/File.h"
~~~

La cabecera agregada incluye los 7 subcomponentes del módulo:

- `Modules/File/Path/Path.h`
- `Modules/File/Stream/Stream.h`
- `Modules/File/Codex/Codex.h`
- `Modules/File/Entry/Entry.h`
- `Modules/File/Directory/Directory.h`
- `Modules/File/Content/Content.h`
- `Modules/File/MMap/MMap.h`
- `Modules/File/Watch/Watch.h`

---

# Visión general

| Subcomponente | Entidades DSL | Responsabilidad |
| --- | --- | --- |
| `Path` | `PACKAGE(Path)` + `SPACE(View)` | `Join`, `Normalize`, `Parent`, `Name`, `Extension`, `IsAbsolute`, `Resolve`, `TempDir`, `CurrentDir` y operaciones sin copia sobre `Text_TView8` (`Name`, `Extension`, `Stem`, `Parent`, `IsAbsolute`). |
| `Stream` | `OBJECT(Stream)` | `Open`, `Close`, `Read`, `ReadAll`, `ReadAt`, `Write`, `WriteAll`, `WriteAt`, `Seek`, `Tell`, `Size`, `Truncate`, `Flush`, `Sync`, `Lock`, `Unlock`, `IsOpen`, `Flags`. |
| `Codex` | `OBJECT(Codex)` | Equivalente con búfer a `FILE *`: `Open`/`OpenWithBuffer`, `Attach`/`AttachWithBuffer`, `SetBufferMode` (`FULL`/`LINE`/`NONE`), `Read`, `ReadAll`, `ReadByte`, `PeekByte`, `ReadLine`, `Write`, `WriteAll`, `WriteByte`, `WriteString`, `WriteLine`, `Flush`, `Sync`, `Seek`, `Tell`, `Size`, `IsOpen`, `IsEOF`. |
| `Entry` | `STRUCT(Info)`, `STRUCT(DirEntry)`, `PACKAGE(Entry)` | `Info` (con marcas de tiempo `Chrono_TInstant`), `Exists`, `Copy`, `Move`, `Remove`, `CreateSymlink`, `ReadLink`. |
| `Directory` | `OBJECT(DirectoryIterator)`, `PACKAGE(Directory)` | `Create`, `CreateAll`, `Remove`, `RemoveAll` e iterador `DirectoryIterator` (`Open`, `Next`, `Close`, `IsOpen`). |
| `Content` | `PACKAGE(Content)` | `VARIANT(Load, ...)` (`Load`, `LoadWithAllocator`, `LoadText`, `LoadTextWithAllocator`), `Save`, `Append`, `SaveAtomic`. |
| `MMap` | `OBJECT(MMap)` | Mapeo en memoria (`Open`, `OpenStream`, `Close`, `Sync`, `SyncRange`, `Lock`, `LockRange`, `Unlock`, `UnlockRange`, `Data`, `Size`, `Offset`, `IsMapped`, `IsWritable`). |
| `Watch` | `STRUCT(WatchEvent)`, `OBJECT(Watcher)` | `Start`, `Stop`, `Add`, `Remove`, `Poll` (cursor en búfer sin pérdida de eventos), `Dispatch`, `EVENT_PROCEDURE(Changed)`, `IsRunning`, `WatchCount`. Backends nativos en Linux (`inotify`), Windows (`ReadDirectoryChangesW`) y macOS/BSD (`kqueue`). |

La emisión de `FunctionTable` puede deshabilitarse globalmente mediante `FILE_DISABLE_FUNCTION_TABLE` o por objetivo mediante `FILE_<OBJETIVO>_DISABLE_FUNCTION_TABLE`.

---

# Referencia rápida

## `Path`

~~~c
char path[256];
size_t required = 0U;
OPSTATUS status = MODULE_CALL(File, Path, Join, ("/var/log", "app.log", path, sizeof(path), &required));
~~~

- **`TempDir` / `CurrentDir`:** consultan `GetTempPathW` / `GetCurrentDirectoryW` en Windows y `TMPDIR` (respaldo `/tmp`) / `getcwd` en POSIX.

## `Stream`

~~~c
MODULE_TYPE(File, Stream) stream = {0};
uint32_t flags = MODULE_CONST(File, OpenFlag, READ) |
                 MODULE_CONST(File, OpenFlag, WRITE) |
                 MODULE_CONST(File, OpenFlag, CREATE);
if (MODULE_FUNC(File, Stream, Open)(&stream, "data.bin", flags) == STATUS_CONST(SUCCESS)) {
  /* ReadAt / WriteAt no modifican el cursor actual (Tell); Lock/Unlock protegen el acceso concurrente */
  MODULE_CALL(File, Stream, Close, (&stream));
}
~~~

## `Entry` & `Directory`

- `Entry_Info(path, followLinks, &outInfo)` rellena `kind` (`File_Kind_*`), `size` y `modified`/`accessed` (`Chrono_TInstant`).
- `Entry_CreateSymlink` / `Entry_ReadLink` gestionan enlaces simbólicos (POSIX y Win32).
- `Directory_RemoveAll(path)` elimina recursivamente sin seguir enlaces simbólicos.

## `Content`

- `Content_Load` / `Content_LoadText` usan `Memory_Allocator_Default()`.
- `Content_LoadWithAllocator` / `Content_LoadTextWithAllocator` aceptan cualquier `Memory_TAllocator` (p. ej. `Memory_TArena`).
- `Content_SaveAtomic` escribe en un archivo temporal exclusivo, ejecuta `Sync` y lo mueve atómicamente al destino.

## `MMap` & `Watcher`

- `MMap` admite desplazamientos arbitrarios (alineados internamente por página en POSIX o por granularidad de asignación en Windows) y devuelve `STATUS_CONST(NOT_SUPPORTED)` en WASI/WASM.
- `Watcher_Poll` drena eventos manteniendo un cursor interno entre llamadas incluso cuando `maxEvents` es menor que el lote pendiente, devolviendo `STATUS_CONST(NOT_SUPPORTED)` donde no exista backend nativo. `Watcher_Dispatch` sondea y emite `EVENT_PROCEDURE(Changed)` (`Changed_Subscribe` / `Changed_Unsubscribe`).
