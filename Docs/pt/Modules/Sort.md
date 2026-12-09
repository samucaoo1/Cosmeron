# Sort

O módulo **Sort** fornece algoritmos de ordenação em C11 sem dependências externas, utilitários de array, ordenação radix para inteiros, algoritmos esotéricos e wrappers tipados dual-mode (`.def`) construídos sobre a Cosmic DSL para alvos nativos e WebAssembly (`WASI` / `Emscripten`).

## Cabeçalhos

~~~c
#include "Cosmeron/Modules/Sort/Sort.h"
~~~

O cabeçalho guarda-chuva inclui todos os subcomponentes:

- `Modules/Sort/Utility/Utility.h`
- `Modules/Sort/Array/Array.h`
- `Modules/Sort/Classical/Classical.h`
- `Modules/Sort/Integer/Integer.h`
- `Modules/Sort/Esoteric/Esoteric.h`
- `Modules/Sort/Typed/Typed.def`

---

# Visão Geral

| Subcomponente | Entidades DSL | Responsabilidade |
| --- | --- | --- |
| `Common` | `ENUM_EX(Order)` | Ordem de ordenação (`ASCENDING`, `DESCENDING`), validação e helpers de troca. |
| `Utility` | `PACKAGE(Utility)` | `IsSorted` e `Reverse` para arrays genéricos. |
| `Array` | `PACKAGE(Array)` | Ordenações de uso geral e estáveis (`Sort`, `Stable`, `StableWithBuffer`, `Insertion`, `Heap`, `Intro`, `Merge`). |
| `Classical` | `PACKAGE(Classical)` | 11 algoritmos clássicos (`Bubble`, `Cocktail`, `Comb`, `Gnome`, `OddEven`, `Selection`, `DoubleSelection`, `Shell`, `Pancake`, `Quick`, `QuickThreeWay`). |
| `Integer` | `PACKAGE(Integer)` | Radix sort LSB de 8 bits por passada (`Radix_U32`, `Radix_I32`, `Radix_U64`, `Radix_I64` e `RadixWithBuffer_*`). |
| `Esoteric` | `PACKAGE(Esoteric)` | `Stalin`, `Bogo`, `Bozo`, `Stooge`, `Slow` e `Miracle`. |
| `Typed` | `TEMPLATE_Sort_Typed` | Template `.def` dual-mode gerando wrappers tipados sobre `Array` e `Utility`. |

A emissão de `FunctionTable` pode ser desabilitada globalmente via `SORT_DISABLE_FUNCTION_TABLE` ou por alvo via `SORT_<ALVO>_DISABLE_FUNCTION_TABLE`.
