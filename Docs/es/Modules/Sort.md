# Sort

El módulo **Sort** proporciona algoritmos de ordenamiento en C11 sin dependencias externas, utilidades de arreglos, ordenamiento radix para enteros, algoritmos esotéricos y wrappers tipados dual-mode (`.def`) construidos sobre la Cosmic DSL para plataformas nativas y WebAssembly (`WASI` / `Emscripten`).

## Encabezados

~~~c
#include "Cosmeron/Modules/Sort/Sort.h"
~~~

El encabezado paraguas incluye todos los subcomponentes:

- `Modules/Sort/Utility/Utility.h`
- `Modules/Sort/Array/Array.h`
- `Modules/Sort/Classical/Classical.h`
- `Modules/Sort/Integer/Integer.h`
- `Modules/Sort/Esoteric/Esoteric.h`
- `Modules/Sort/Typed/Typed.def`

---

# Resumen

| Subcomponente | Entidades DSL | Responsabilidad |
| --- | --- | --- |
| `Common` | `ENUM_EX(Order)` | Ordenamiento (`ASCENDING`, `DESCENDING`), validación y helpers de intercambio. |
| `Utility` | `PACKAGE(Utility)` | `IsSorted` y `Reverse` sobre arreglos genéricos. |
| `Array` | `PACKAGE(Array)` | Algoritmos generales y estables (`Sort`, `Stable`, `StableWithBuffer`, `Insertion`, `Heap`, `Intro`, `Merge`). |
| `Classical` | `PACKAGE(Classical)` | 11 algoritmos clásicos (`Bubble`, `Cocktail`, `Comb`, `Gnome`, `OddEven`, `Selection`, `DoubleSelection`, `Shell`, `Pancake`, `Quick`, `QuickThreeWay`). |
| `Integer` | `PACKAGE(Integer)` | Radix sort LSB de 8 bits por pasada (`Radix_U32`, `Radix_I32`, `Radix_U64`, `Radix_I64` y `RadixWithBuffer_*`). |
| `Esoteric` | `PACKAGE(Esoteric)` | `Stalin`, `Bogo`, `Bozo`, `Stooge`, `Slow` y `Miracle`. |
| `Typed` | `TEMPLATE_Sort_Typed` | Plantilla `.def` dual-mode que genera wrappers tipados sobre `Array` y `Utility`. |

La emisión de `FunctionTable` se puede desactivar globalmente mediante `SORT_DISABLE_FUNCTION_TABLE` o por objetivo mediante `SORT_<OBJETIVO>_DISABLE_FUNCTION_TABLE`.
