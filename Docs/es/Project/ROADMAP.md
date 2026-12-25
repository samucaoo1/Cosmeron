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

## En progreso

- `Modules/Database` — **60%** (implementación y refactorización de Magnetar)

## Nuevos módulos planificados — Prioridad Alta

- `System` — Creación de subprocesos con pipes y timeouts, variables de entorno y rutas estándar del SO (`XDG`/`AppData`/`Temp`), señales portables (POSIX / Win32), información del sistema (conteo de CPUs, tamaño de página, memoria física, hostname) y carga dinámica de bibliotecas (`DynLib`), con degradación limpia en WASI.
- `Encoding` — Codecs estrictos Base64/Base64URL, Base32 y Hex; parser de URI/URL RFC 3986 y percent-encoding; UUID (v4/v7) y ULID; utilidades binarias (endianness, LEB128/Varint y opcionalmente CBOR/MessagePack sobre `Memory/Stream`).
- `Pattern` — Matcher de Glob/Wildcard (`*.c`, `**/*.h`, integrado con `File/Directory` y `CLI`) y motor Regex lineal Thompson NFA/DFA (con soporte UTF-8 y sin ReDoS).
- `Reactor` — Bucle de eventos unificado (`epoll`/`kqueue`/`poll`/`WSAPoll`) integrando `Network/Poll`, `File/Watch`, timers de `Chrono`, señales de `System` y wakeup entre hilos.

## Nuevos módulos planificados — Prioridad Media

- `Test` — Módulo de pruebas y micro-benchmarking sin dependencias con aserciones para `OPSTATUS`/`CMPOUT`/`View`, ejecutor de suites con filtros (salida en color/TAP/JSON), benchmarks basados en `Chrono` y property-based testing basado en `Random`.
- `Protocol` — Parser/serializador `HTTP/1.1` desacoplado del transporte (headers, transferencia chunked, cliente/servidor ligero) y framing/handshake `WebSocket` sobre `Network`, `Security` y `Encoding`.
- `Serialize` — Serialización/deserialización declarativa de structs (`JSON`, `TOML`, `YAML`, binario) y validación de esquemas sobre tablas X-Macro de Cosmic DSL.
- `VFS` — Sistema de archivos virtual que monta disco (`File`), memoria (`Memory/Stream`) y archivos empaquetados (`Compression/Zip`, `.tar`, `.pak`) bajo una API portable unificada (nativo y WASM).
- `IPC` — Comunicación entre procesos mediante memoria compartida (`shm_open`/`CreateFileMapping`), Unix Domain Sockets / Named Pipes y semáforos con nombre.
- `Profile` — Zonas de profiling por ámbito (`DEFER` + `Chrono/Clock`, exportación Chrome Trace JSON) y métricas ligeras (counters, gauges, histograms).

## Nuevos módulos planificados — Opcional / Futuro

- `I18n` — Catálogos de traducción, reglas de pluralización y formateo regional de números/fechas/monedas para `CLI` y `UI`.

## Expansiones planificadas (módulos existentes)

- `Math` — Álgebra Lineal (`Vec2`/`Vec3`/`Vec4`, `Mat3`/`Mat4`, `Quat`, interpolación) y primitivas de DSP/FFT para dar soporte a `Graphics` y `Audio`.
- `Security` — Cifrado autenticado (`ChaCha20-Poly1305` AEAD) y KDFs de contraseña (`PBKDF2` / `Argon2`).
- `Core/SIMD` — Abstracción ligera y portable de vectores SIMD (`SSE2`/`AVX2`, `NEON`, `WASM SIMD128` y fallback escalar en C11) para acelerar `Graphics`, `Audio`, `Math`, `Text` y `Security`.

## Objetivos de plataforma y destino

- **WebAssembly** (`WASI` / `Emscripten`) como destino de primera clase junto con Linux, BSD, macOS y Windows.
- **C11 sin dependencias** con DSL declarativo (`MODULE`, `PACKAGE`, `OBJECT`, `STRUCT`, `TEMPLATE_*`, `ENUM`, `CALLABLE`, `DELEGATE`, `EVENT_*`).
