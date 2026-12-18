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
- `Modules/File` — **100%**
- `Modules/Graphics` — **100%**
- `Modules/Input` — **100%**
- `Modules/Logging` — **100%**
- `Modules/Math` — **100%**
- `Modules/Network` — **100%**
- `Modules/Numeric` — **100%**
- `Modules/Parsing` — **100%**
- `Modules/Random` — **100%**
- `Modules/Security` — **100%**
- `Modules/Sort` — **100%**
- `Modules/Text` — **100%**
- `Modules/Tuple` — **100%**
- `Modules/UI` — **100%**

## Em andamento

- `Modules/Database` — **60%** (implementação e refatoração do Magnetar)

## Novos módulos planejados — Prioridade Alta

- `System` — Spawn de subprocessos com pipes e timeouts, variáveis de ambiente e diretórios padrão do SO (`XDG`/`AppData`/`Temp`), sinais portáveis (POSIX / Win32), informações do sistema (contagem de CPUs, tamanho de página, memória física, hostname) e carregamento dinâmico de bibliotecas (`DynLib`), com degradação limpa em WASI.
- `Encoding` — Codecs estritos Base64/Base64URL, Base32 e Hex; parser de URI/URL RFC 3986 e percent-encoding; UUID (v4/v7) e ULID; utilitários binários (endianness, LEB128/Varint e opcionalmente CBOR/MessagePack sobre `Memory/Stream`).
- `Pattern` — Matcher de Glob/Wildcard (`*.c`, `**/*.h`, integrado a `File/Directory` e `CLI`) e motor Regex linear Thompson NFA/DFA (com suporte a UTF-8 e sem ReDoS).
- `Reactor` — Loop de eventos unificado (`epoll`/`kqueue`/`poll`/`WSAPoll`) integrando `Network/Poll`, `File/Watch`, timers de `Chrono`, sinais de `System` e wakeup entre threads.

## Novos módulos planejados — Prioridade Média

- `Test` — Módulo de testes e micro-benchmarking sem dependências com asserções para `OPSTATUS`/`CMPOUT`/`View`, runner de suítes com filtros (saída colorida/TAP/JSON), benchmarks via `Chrono` e property-based testing via `Random`.
- `Protocol` — Parser/serializador `HTTP/1.1` desacoplado de transporte (headers, chunked transfer, cliente/servidor leve) e framing/handshake `WebSocket` sobre `Network`, `Security` e `Encoding`.
- `Serialize` — Serialização/desserialização declarativa de structs (`JSON`, `TOML`, `YAML`, binário) e validação de esquema sobre tabelas X-Macro da Cosmic DSL.
- `VFS` — Sistema de arquivos virtual montando disco (`File`), memória (`Memory/Stream`) e arquivos empacotados (`Compression/Zip`, `.tar`, `.pak`) sob uma API portável unificada (nativo e WASM).
- `IPC` — Comunicação entre processos via memória compartilhada (`shm_open`/`CreateFileMapping`), Unix Domain Sockets / Named Pipes e semáforos nomeados.
- `Profile` — Zonas de profiling por escopo (`DEFER` + `Chrono/Clock`, exportação Chrome Trace JSON) e métricas leves (counters, gauges, histograms).

## Novos módulos planejados — Opcional / Futuro

- `I18n` — Catálogos de tradução, regras de pluralização e formatação regional de números/datas/moedas para `CLI` e `UI`.

## Expansões planejadas (módulos existentes)

- `Math` — Álgebra Linear (`Vec2`/`Vec3`/`Vec4`, `Mat3`/`Mat4`, `Quat`, interpolação) e primitivas de DSP/FFT para suportar `Graphics` e `Audio`.
- `Security` — Criptografia autenticada (`ChaCha20-Poly1305` AEAD) e KDFs de senha (`PBKDF2` / `Argon2`).
- `Core/SIMD` — Abstração fina e portável de vetores SIMD (`SSE2`/`AVX2`, `NEON`, `WASM SIMD128` e fallback escalar em C11) para acelerar `Graphics`, `Audio`, `Math`, `Text` e `Security`.

## Objetivos de plataforma e destino

- **WebAssembly** (`WASI` / `Emscripten`) como destino de primeira classe, junto com Linux, BSD, macOS e Windows.
- **C11 sem dependências** com DSL declarativa (`MODULE`, `PACKAGE`, `OBJECT`, `STRUCT`, `TEMPLATE_*`, `ENUM`, `CALLABLE`, `DELEGATE`, `EVENT_*`).
