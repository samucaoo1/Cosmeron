# Roadmap de pré-lançamento da Cosmeron

> **Slogan:** *A universe belong*

A Cosmeron está entrando na fase de **pré-lançamento**, com versões menores e focadas. Todo o código refatorado fica em `Codespace/Cosmeron/`, enquanto os módulos que aguardam refatoração ficam em `Roadmap/Cosmeron/`.

## Módulos refatorados (100%)

- `Core` — **100%** (Preprocessor, DSL, Memory, Outcome, Detect, Error etc.)
- `Modules/CLI` — **100%**
- `Modules/Chrono` — **100%**
- `Modules/Compression` — **100%**
- `Modules/Concurrency` — **100%**
- `Modules/Container` — **100%**
- `Modules/File` — **100%**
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

## Refatorações pendentes (`Roadmap/Cosmeron/Modules/`)

- `Audio`
- `Database`
- `Graphics`

## Objetivos de plataforma e destino

- **WebAssembly** (`WASI` / `Emscripten`) como destino de primeira classe, junto com Linux, BSD, macOS e Windows.
- **C11 sem dependências** com DSL declarativa (`MODULE`, `PACKAGE`, `OBJECT`, `STRUCT`, `TEMPLATE_*`, `ENUM`, `CALLABLE`, `DELEGATE`, `EVENT_*`).
