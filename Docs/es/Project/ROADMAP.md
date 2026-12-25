# Hoja de ruta de pre-lanzamiento de Cosmeron

> **Lema:** *A universe belong*

Cosmeron está entrando en la fase de **pre-lanzamiento**, con versiones más pequeñas y enfocadas. Todo el código refactorizado se encuentra en `Codespace/Cosmeron/`, mientras que el backlog de próximos módulos y expansiones se registra en `Roadmap/TODO.next`.

## Módulos refactorizados (100%)

- `Core` — **100%** (Preprocessor, DSL, Memory, Outcome, Detect, Error, etc.)
- `Modules/Audio` — **100%**
- `Modules/CLI` — **100%**
- `Modules/Chrono` — **100%**
- `Modules/Compression` — **100%**
- `Modules/Concurrency` — **100%**
- `Modules/Container` — **100%**
- `Modules/Database` — **100%** (Magnetar + MagnetarSQL)
- `Modules/Encoding` — **100%** (Hex, Base64, Base32, URI/Percent, UUID v3/v4/v5/v7, ULID, Wire, CBOR)
- `Modules/File` — **100%**
- `Modules/Graphics` — **100%**
- `Modules/IPC` — **100%** (SharedMemory, Channel, ChannelListener, NamedSemaphore)
- `Modules/Input` — **100%**
- `Modules/Locale` — **100%** (LanguageTag, Plural, Format, Catalog)
- `Modules/Logging` — **100%**
- `Modules/Math` — **100%**
- `Modules/Network` — **100%**
- `Modules/Numeric` — **100%**
- `Modules/Parsing` — **100%**
- `Modules/Pattern` — **100%** (Glob, Regex, Walk)
- `Modules/Profile` — **100%** (Trace, ZoneScope, Counter, Gauge, Histogram, Registry)
- `Modules/Protocol` — **100%** (Transport, HTTP/1.1, HttpReactor, WebSocket)
- `Modules/Random` — **100%**
- `Modules/Reactor` — **100%** (Timer, Loop, Integration)
- `Modules/Security` — **100%**
- `Modules/Serialize` — **100%** (Schema, JSON, TOML, YAML, CBOR, Binary, Codec)
- `Modules/Sort` — **100%**
- `Modules/System` — **100%** (Env, Paths, Info, Signal, DynLib, Process, Pipe, Command)
- `Modules/Test` — **100%** (Assert, Runner, Benchmark, Property)
- `Modules/Text` — **100%**
- `Modules/Tuple` — **100%**
- `Modules/UI` — **100%**
- `Modules/VFS` — **100%** (Mount, FileSystem, MemoryMount, DiskMount, ZipMount, TarMount, PakMount)

## En progreso

*(Ningún módulo en progreso.)*

## Nuevos módulos planificados — Prioridad Alta

*(Todos los módulos de prioridad alta implementados.)*

## Nuevos módulos planificados — Prioridad Media

*(Todos los módulos de prioridad media implementados.)*

## Nuevos módulos planificados — Opcional / Futuro

*(Todos los módulos opcionales/futuros implementados.)*

## Expansiones planificadas (módulos existentes)

*(Todas las expansiones planificadas implementadas: `Math` Álgebra Lineal + DSP/FFT, `Security` ChaCha20-Poly1305 + PBKDF2 + Argon2, `Core/SIMD`.)*

## Objetivos de plataforma y destino

- **WebAssembly** (`WASI` / `Emscripten`) como destino de primera clase junto con Linux, BSD, macOS y Windows.
- **C11 sin dependencias** con DSL declarativo (`MODULE`, `PACKAGE`, `OBJECT`, `STRUCT`, `TEMPLATE_*`, `ENUM`, `CALLABLE`, `DELEGATE`, `EVENT_*`).
