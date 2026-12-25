# Cosmeron Pre-Release Roadmap

> **Slogan:** *A universe belong*

Cosmeron is entering **pre-release** with smaller, focused releases. All refactored modules live in `Codespace/Cosmeron/`, while upcoming work is tracked in `Roadmap/TODO.next`.

## Refactored Modules (100%)

- `Core` — **100%** (Preprocessor, DSL, Memory, Outcome, Detect, Error, etc.)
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

## In Progress

- `Modules/Database` — **60%** (Magnetar implementation and refactoring)

## Planned Modules — High Priority

- `System` — Subprocess spawning with pipes and timeouts, environment variables & standard OS paths (`XDG`/`AppData`/`Temp`), portable signals (POSIX / Win32), system info (CPU count, page size, physical memory, hostname), and portable dynamic library loading (`DynLib`), with clean WASI degradation.
- `Encoding` — Strict Base64/Base64URL, Base32, and Hex codecs; RFC 3986 URI/URL parser & percent-encoding; UUID (v4/v7) and ULID; binary wire helpers (endianness, LEB128/Varint, optional CBOR/MessagePack over `Memory/Stream`).
- `Pattern` — Glob/wildcard matcher (`*.c`, `**/*.h`, integrating with `File/Directory` and `CLI`) and linear-time Thompson NFA/DFA Regex engine (UTF-8 aware, zero ReDoS).
- `Reactor` — Unified event loop (`epoll`/`kqueue`/`poll`/`WSAPoll`) integrating `Network/Poll`, `File/Watch`, `Chrono` timers, `System` signals, and cross-thread wakeups.

## Planned Modules — Medium Priority

- `Test` — Zero-dependency testing & micro-benchmarking module with `OPSTATUS`/`CMPOUT`/`View` assertions, filtered suite runner (color/TAP/JSON output), `Chrono`-based benchmarks, and `Random`-based property testing.
- `Protocol` — Transport-agnostic `HTTP/1.1` parser/serializer (headers, chunked transfer, lightweight client/server) and `WebSocket` framing/handshake over `Network`, `Security`, and `Encoding`.
- `Serialize` — Declarative struct serialization/deserialization (`JSON`, `TOML`, `YAML`, binary) and schema validation built on Cosmic DSL X-Macro field tables.
- `VFS` — Virtual File System mounting disk (`File`), memory (`Memory/Stream`), and archives (`Compression/Zip`, `.tar`, `.pak`) under a unified portable API (native & WASM).
- `IPC` — Inter-process communication via shared memory (`shm_open`/`CreateFileMapping`), Unix Domain Sockets / Named Pipes, and named semaphores.
- `Profile` — Scoped profiling zones (`DEFER` + `Chrono/Clock`, Chrome Trace JSON export) and lightweight metrics (counters, gauges, histograms).

## Planned Modules — Optional / Future

- `I18n` — Translation catalogs, pluralization rules, and locale-aware number/date/currency formatting for `CLI` and `UI`.

## Planned Expansions (Existing Modules)

- `Math` — Linear Algebra (`Vec2`/`Vec3`/`Vec4`, `Mat3`/`Mat4`, `Quat`, interpolation) and DSP/FFT primitives to support `Graphics` and `Audio`.
- `Security` — Authenticated encryption (`ChaCha20-Poly1305` AEAD) and password KDFs (`PBKDF2` / `Argon2`).
- `Core/SIMD` — Thin portable SIMD vector abstraction (`SSE2`/`AVX2`, `NEON`, `WASM SIMD128`, and scalar C11 fallback) to accelerate `Graphics`, `Audio`, `Math`, `Text`, and `Security`.

## Platform & Target Goals

- **WebAssembly** (`WASI` / `Emscripten`) as a first-class target alongside Linux, BSD, macOS, and Windows.
- **Zero-dependency C11** with declarative DSL (`MODULE`, `PACKAGE`, `OBJECT`, `STRUCT`, `TEMPLATE_*`, `ENUM`, `CALLABLE`, `DELEGATE`, `EVENT_*`).
