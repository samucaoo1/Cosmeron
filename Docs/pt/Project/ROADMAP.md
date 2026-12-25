# Roadmap de pré-lançamento da Cosmeron

> **Slogan:** *A universe belong*

A Cosmeron está entrando na fase de **pré-lançamento**, com versões menores e focadas. Todo o código refatorado fica em `Codespace/Cosmeron/`, enquanto o backlog de próximos módulos e expansões fica em `Roadmap/TODO.next`.

## Módulos refatorados (100%)

- `Core` — **100%** (Preprocessor, DSL, Memory, Outcome, Detect, Error etc.)
- `Modules/Audio` — **100%**
- `Modules/CLI` — **100%**
- `Modules/Chrono` — **100%**
- `Modules/Compression` — **100%**
- `Modules/Concurrency` — **100%**
- `Modules/Container` — **100%**
- `Modules/Encoding` — **100%** (Hex, Base64, Base32, URI/Percent, UUID v3/v4/v5/v7, ULID, Wire, CBOR)
- `Modules/File` — **100%**
- `Modules/Graphics` — **100%**
- `Modules/IPC` — **100%** (SharedMemory, Channel, ChannelListener, NamedSemaphore)
- `Modules/Input` — **100%**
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

## Em andamento

- `Modules/Database` — **60%** (implementação e refatoração do Magnetar)

## Novos módulos planejados — Prioridade Alta

*(Todos os módulos de prioridade alta implementados.)*

## Novos módulos planejados — Prioridade Média

*(Todos os módulos de prioridade média implementados.)*

## Novos módulos planejados — Opcional / Futuro

- `I18n` — Catálogos de tradução, regras de pluralização e formatação regional de números/datas/moedas para `CLI` e `UI`.

## Expansões planejadas (módulos existentes)

- `Math` — Álgebra Linear (`Vec2`/`Vec3`/`Vec4`, `Mat3`/`Mat4`, `Quat`, interpolação) e primitivas de DSP/FFT para suportar `Graphics` e `Audio`.
- `Security` — Criptografia autenticada (`ChaCha20-Poly1305` AEAD) e KDFs de senha (`PBKDF2` / `Argon2`).
- `Core/SIMD` — Abstração fina e portável de vetores SIMD (`SSE2`/`AVX2`, `NEON`, `WASM SIMD128` e fallback escalar em C11) para acelerar `Graphics`, `Audio`, `Math`, `Text` e `Security`.

## Objetivos de plataforma e destino

- **WebAssembly** (`WASI` / `Emscripten`) como destino de primeira classe, junto com Linux, BSD, macOS e Windows.
- **C11 sem dependências** com DSL declarativa (`MODULE`, `PACKAGE`, `OBJECT`, `STRUCT`, `TEMPLATE_*`, `ENUM`, `CALLABLE`, `DELEGATE`, `EVENT_*`).
