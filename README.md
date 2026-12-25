<p align="center">
  <img src="Docs/Assets/Brand/Cosmeron_8.0_magnetar.jpeg" alt="Cosmeron — A Universe Beyond" width="100%">
</p>

<p align="center">
  <strong>A Universe Beyond</strong><br>
  <sub> Version 8.4.1 · Magnetar </sub>
</p>
<p align="center">
  <img src=".github/badges/c11.svg" alt="C11">
  <img src=".github/badges/platforms.svg" alt="Platforms">
  <img src=".github/badges/license.svg" alt="License">
</p>

<p align="center">
  <img src=".github/badges/entropy.svg" alt="Entropy">
  <img src=".github/badges/loc.svg" alt="Lines of Code">
</p>

Cosmeron is a zero-dependency **C11** ecosystem and standard
library built around of **Cosmic DSL** for safe, modular,
and portable systems programming—targeting native platforms
(Linux, BSD, macOS, Windows) as well as **WebAssembly**
(`WASI` / `Emscripten`).

## Development Progress

**Overall Progress: 100% (33/33 modules)**

```text
MODULES
├── Core              [####################] 100%
├── Audio             [####################] 100%
├── CLI               [####################] 100%
├── Chrono            [####################] 100%
├── Compression       [####################] 100%
├── Concurrency       [####################] 100%
├── Container         [####################] 100%
├── Database          [####################] 100%
├── Encoding          [####################] 100%
├── File              [####################] 100%
├── Graphics          [####################] 100%
├── IPC               [####################] 100%
├── Input             [####################] 100%
├── Locale            [####################] 100%
├── Logging           [####################] 100%
├── Math              [####################] 100%
├── Network           [####################] 100%
├── Numeric           [####################] 100%
├── Parsing           [####################] 100%
├── Pattern           [####################] 100%
├── Profile           [####################] 100%
├── Protocol          [####################] 100%
├── Random            [####################] 100%
├── Reactor           [####################] 100%
├── Security          [####################] 100%
├── Serialize         [####################] 100%
├── Sort              [####################] 100%
├── System            [####################] 100%
├── Test              [####################] 100%
├── Text              [####################] 100%
├── Tuple             [####################] 100%
├── UI                [####################] 100%
└── VFS               [####################] 100%
```

Progress represents the implementation and refactoring
status of each module, not test coverage.

---

## Documentation

- [English (Default)](Docs/en/README.md)
- [Português](Docs/pt/README.md)
- [Español (LATAM)](Docs/es/README.md)

---

## License

Cosmeron is licensed under the **European Union Public
Licence 1.2 (EUPL-1.2)**. The canonical licence is available
in the repository root as [`LICENSE`](LICENSE), with official
language copies in [English](Docs/en/LICENSE.md),
[Português](Docs/pt/LICENSE.md), and
[Español](Docs/es/LICENSE.md).

---

## Cosmic DSL - The brand new Declarative C11 DSL

Cosmeron replaces ad-hoc boilerplate with a clean,
type-safe declarative DSL in pure C11:

- **Modules & Packages (`MODULE`, `PACKAGE`)**:
  Unified namespacing with zero global namespace pollution.
- **Objects & Pure POD Structs (`OBJECT`, `STRUCT`)**:
  Encapsulated types and zero-overhead data containers.
- **Strict Function Contracts**:
  `OPERATION`, `PREDICATE`, `FUNCTION`, `PROCEDURE`
  and `COMPARISON`.
- **Dual-Mode Templates**:
  `TEMPLATE_OBJECT`, `TEMPLATE_PACKAGE`, `TEMPLATE_STRUCT`.
- **X-Macro Enums, Callables, Delegates & Events**:
  Zero-heap-allocation reactive events, stateless callables, and stateful delegates.

---

## Targets & Pre-Release

- **Native**: Linux, FreeBSD, OpenBSD, NetBSD, macOS, Windows.
- **WebAssembly**: `WASI` and `Emscripten`.
- **Refactored vs. Pending**:
  See the [Roadmap](Docs/en/Project/ROADMAP.md).

---

## Repository Structure

```text
Cosmeron/
├── Codespace/
│   ├── Cosmeron/
│   ├── Tests/
│   └── Examples/
├── Roadmap/
├── Docs/
│   ├── en/
│   ├── pt/
│   └── es/
└── .github/
```

---

## Governance

- [Code of Conduct](.github/CODE_OF_CONDUCT.md)
- [Contributing](.github/CONTRIBUTING.md)
- [Security Policy](.github/SECURITY.md)
