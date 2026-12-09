# Sort

The **Sort** module provides zero-dependency C11 sorting algorithms, array utilities, radix integer sorts, esoteric sorts, and typed dual-mode `.def` wrappers built on the Cosmic DSL across all native and WebAssembly (`WASI` / `Emscripten`) targets.

## Headers

~~~c
#include "Cosmeron/Modules/Sort/Sort.h"
~~~

The umbrella header includes all subcomponents:

- `Modules/Sort/Utility/Utility.h`
- `Modules/Sort/Array/Array.h`
- `Modules/Sort/Classical/Classical.h`
- `Modules/Sort/Integer/Integer.h`
- `Modules/Sort/Esoteric/Esoteric.h`
- `Modules/Sort/Typed/Typed.def`

---

# Overview

| Subcomponent | DSL Entities | Responsibility |
| --- | --- | --- |
| `Common` | `ENUM_EX(Order)` | Shared sort order (`ASCENDING`, `DESCENDING`), validation, and swap helpers. |
| `Utility` | `PACKAGE(Utility)` | `IsSorted` and `Reverse` over arbitrary element arrays. |
| `Array` | `PACKAGE(Array)` | General-purpose and stable sorts (`Sort`, `Stable`, `StableWithBuffer`, `Insertion`, `Heap`, `Intro`, `Merge`). |
| `Classical` | `PACKAGE(Classical)` | 11 classical algorithms (`Bubble`, `Cocktail`, `Comb`, `Gnome`, `OddEven`, `Selection`, `DoubleSelection`, `Shell`, `Pancake`, `Quick`, `QuickThreeWay`). |
| `Integer` | `PACKAGE(Integer)` | 8-bit-pass LSB radix sorts (`Radix_U32`, `Radix_I32`, `Radix_U64`, `Radix_I64` and `RadixWithBuffer_*`). |
| `Esoteric` | `PACKAGE(Esoteric)` | `Stalin`, `Bogo`, `Bozo`, `Stooge`, `Slow`, and `Miracle`. |
| `Typed` | `TEMPLATE_Sort_Typed` | Dual-mode `.def` template generating typed wrappers over `Array` and `Utility`. |

`FunctionTable` emission can be disabled globally via `SORT_DISABLE_FUNCTION_TABLE` or per target via `SORT_<TARGET>_DISABLE_FUNCTION_TABLE`.
