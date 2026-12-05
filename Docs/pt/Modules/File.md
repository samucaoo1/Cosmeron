# File

O módulo **File** fornece uma camada completa de sistema de arquivos e I/O em C11 sem dependências externas, cobrindo manipulação de caminhos e `Text_TView8`, streams posicionais e sequenciais, metadados e links simbólicos, iteração e remoção recursiva de diretórios, leitura/escrita atômica com alocadores da `Core/Memory`, mapeamento em memória (`MMap`) e monitoramento reativo de eventos do sistema de arquivos (`Watcher`) para Linux, Windows, macOS/BSD e WASI/WASM.

## Cabeçalhos

~~~c
#include "Cosmeron/Modules/File/File.h"
~~~

O cabeçalho agregado inclui os 7 subcomponentes do módulo:

- `Modules/File/Path/Path.h`
- `Modules/File/Stream/Stream.h`
- `Modules/File/Codex/Codex.h`
- `Modules/File/Entry/Entry.h`
- `Modules/File/Directory/Directory.h`
- `Modules/File/Content/Content.h`
- `Modules/File/MMap/MMap.h`
- `Modules/File/Watch/Watch.h`

---

# Visão geral

| Subcomponente | Entidades DSL | Responsabilidade |
| --- | --- | --- |
| `Path` | `PACKAGE(Path)` + `SPACE(View)` | `Join`, `Normalize`, `Parent`, `Name`, `Extension`, `IsAbsolute`, `Resolve`, `TempDir`, `CurrentDir` e operações zero-cópia em `Text_TView8` (`Name`, `Extension`, `Stem`, `Parent`, `IsAbsolute`). |
| `Stream` | `OBJECT(Stream)` | `Open`, `Close`, `Read`, `ReadAll`, `ReadAt`, `Write`, `WriteAll`, `WriteAt`, `Seek`, `Tell`, `Size`, `Truncate`, `Flush`, `Sync`, `Lock`, `Unlock`, `IsOpen`, `Flags`. |
| `Codex` | `OBJECT(Codex)` | `FILE *` bufferizado da Cosmeron: `Open`/`OpenWithBuffer`, `Attach`/`AttachWithBuffer`, `SetBufferMode` (`FULL`/`LINE`/`NONE`), `Read`, `ReadAll`, `ReadByte`, `PeekByte`, `ReadLine`, `Write`, `WriteAll`, `WriteByte`, `WriteString`, `WriteLine`, `Flush`, `Sync`, `Seek`, `Tell`, `Size`, `IsOpen`, `IsEOF`. |
| `Entry` | `STRUCT(Info)`, `STRUCT(DirEntry)`, `PACKAGE(Entry)` | `Info` (com timestamps `Chrono_TInstant`), `Exists`, `Copy`, `Move`, `Remove`, `CreateSymlink`, `ReadLink`. |
| `Directory` | `OBJECT(DirectoryIterator)`, `PACKAGE(Directory)` | `Create`, `CreateAll`, `Remove`, `RemoveAll` e iterador `DirectoryIterator` (`Open`, `Next`, `Close`, `IsOpen`). |
| `Content` | `PACKAGE(Content)` | `VARIANT(Load, ...)` (`Load`, `LoadWithAllocator`, `LoadText`, `LoadTextWithAllocator`), `Save`, `Append`, `SaveAtomic`. |
| `MMap` | `OBJECT(MMap)` | Mapeamento em memória (`Open`, `OpenStream`, `Close`, `Sync`, `SyncRange`, `Lock`, `LockRange`, `Unlock`, `UnlockRange`, `Data`, `Size`, `Offset`, `IsMapped`, `IsWritable`). |
| `Watch` | `STRUCT(WatchEvent)`, `OBJECT(Watcher)` | `Start`, `Stop`, `Add`, `Remove`, `Poll` (com buffer pendente sem perda de eventos), `Dispatch`, `EVENT_PROCEDURE(Changed)`, `IsRunning`, `WatchCount`. Backends nativos em Linux (`inotify`), Windows (`ReadDirectoryChangesW`) e macOS/BSD (`kqueue`). |

A emissão de `FunctionTable` pode ser desabilitada globalmente via `FILE_DISABLE_FUNCTION_TABLE` ou por alvo via `FILE_<ALVO>_DISABLE_FUNCTION_TABLE`.

---

# Referência rápida

## `Path`

~~~c
char path[256];
size_t required = 0U;
OPSTATUS status = MODULE_CALL(File, Path, Join, ("/var/log", "app.log", path, sizeof(path), &required));
~~~

- **`TempDir` / `CurrentDir`:** consultam `GetTempPathW` / `GetCurrentDirectoryW` no Windows e `TMPDIR` (fallback `/tmp`) / `getcwd` no POSIX.

## `Stream`

~~~c
MODULE_TYPE(File, Stream) stream = {0};
uint32_t flags = MODULE_CONST(File, OpenFlag, READ) |
                 MODULE_CONST(File, OpenFlag, WRITE) |
                 MODULE_CONST(File, OpenFlag, CREATE);
if (MODULE_FUNC(File, Stream, Open)(&stream, "data.bin", flags) == STATUS_CONST(SUCCESS)) {
  /* ReadAt / WriteAt não alteram o cursor atual (Tell); Lock/Unlock protegem acesso concorrente */
  MODULE_CALL(File, Stream, Close, (&stream));
}
~~~

## `Entry` & `Directory`

- `Entry_Info(path, followLinks, &outInfo)` preenche `kind` (`File_Kind_*`), `size` e `modified`/`accessed` (`Chrono_TInstant`).
- `Entry_CreateSymlink` / `Entry_ReadLink` manipulam links simbólicos (POSIX e Win32).
- `Directory_RemoveAll(path)` remove recursivamente sem seguir links simbólicos.

## `Content`

- `Content_Load` / `Content_LoadText` usam `Memory_Allocator_Default()`.
- `Content_LoadWithAllocator` / `Content_LoadTextWithAllocator` aceitam qualquer `Memory_TAllocator` (ex.: `Memory_TArena`).
- `Content_SaveAtomic` grava em arquivo temporário exclusivo, executa `Sync` e move atomicamente para o destino.

## `MMap` & `Watcher`

- `MMap` suporta offsets arbitrários (alinhados internamente por página no POSIX ou por granularidade de alocação no Windows) e retorna `STATUS_CONST(NOT_SUPPORTED)` em WASI/WASM.
- `Watcher_Poll` drena eventos em lote mantendo cursor interno entre chamadas mesmo quando `maxEvents` é menor que o total disponível no kernel, retornando `STATUS_CONST(NOT_SUPPORTED)` onde não houver backend nativo. `Watcher_Dispatch` drena eventos e emite `EVENT_PROCEDURE(Changed)` (`Changed_Subscribe` / `Changed_Unsubscribe`).
