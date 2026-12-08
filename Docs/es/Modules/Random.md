# Random

El módulo **Random** proporciona motores pseudoaleatorios en C11 sin dependencias externas, mezcladores de 64 bits, recolección de entropía de plataforma, fuentes con estado, distribuciones acotadas para enteros/reales/booleanos, mezcla Fisher-Yates y utilidades rápidas construidas sobre la Cosmic DSL para plataformas nativas y WebAssembly (`WASI` / `Emscripten`).

## Encabezados

~~~c
#include "Cosmeron/Modules/Random/Random.h"
~~~

El encabezado paraguas incluye todos los subcomponentes:

- `Modules/Random/Mixer/Mixer.h`
- `Modules/Random/Entropy/Entropy.h`
- `Modules/Random/Engine/Engine.h` (`Lcg`, `Pcg`, `Romu`, `Sfc`, `Splitmix`, `WyRand`, `Xoroshiro`, `Xoshiro`)
- `Modules/Random/Source/Source.h`
- `Modules/Random/Distribution/Distribution.h`
- `Modules/Random/Shuffle/Shuffle.h`
- `Modules/Random/Quick/Quick.h`

---

# Resumen

| Subcomponente | Entidades DSL | Responsabilidad |
| --- | --- | --- |
| `Common` | `STRUCT(EngineDescriptor)`, `STRUCT(EntropyPool)`, `STRUCT(Source)` | Descriptores POD compartidos, pool de entropía y estado de fuente aleatoria. |
| `Mixer` | `PACKAGE(Mixer)` | Mezcladores de 64 bits (`Jenkins`, `Knuth`, `Murmur3`, `Splitmix64`, `Stafford`, `Wang`, `WyHash`, `Xorshift`). |
| `Entropy` | `PACKAGE(EntropyPool)`, `PACKAGE(Entropy)` | CSPRNG del SO (`System`) y recolección portátil de entropía (`Address`, `Clock`, `Jitter`, `Thread`, `Time`, `Collect`). |
| `Engine` | `PACKAGE(<Engine>)`, `STRUCT(<Engine>State)` | 8 motores PRNG con `Seed`, `Next` y `Descriptor`. |
| `Source` | `PACKAGE(Source)` | Ciclo de vida de fuentes PRNG (`Init`, `InitWithState`, `InitSystem`, `Reseed`, `NextU64`, `Destroy`). |
| `Distribution` | `PACKAGE(Distribution)` | Generación uniforme sin sesgo (`U64`, `I64`, `F64`, `F64Range`, `Bool`, `Bytes`). |
| `Shuffle` | `PACKAGE(Shuffle)` | Mezcla Fisher-Yates (`ArrayFromSource`, `Array`). |
| `Quick` | `PACKAGE(Quick)` | Generadores rápidos (`U64`, `U64FromSeed`, `RangeU64`, `RangeI64`, `F64`, `Bool`). |

La emisión de `FunctionTable` se puede desactivar globalmente mediante `RANDOM_DISABLE_FUNCTION_TABLE` o por objetivo mediante `RANDOM_<OBJETIVO>_DISABLE_FUNCTION_TABLE`.
