# Random

The **Random** module provides zero-dependency C11 pseudo-random number engines, 64-bit mixers, platform entropy collection, stateful random sources, bounded integer/real/boolean distributions, Fisher-Yates shuffling, and quick helpers built on the Cosmic DSL across all native and WebAssembly (`WASI` / `Emscripten`) targets.

## Headers

~~~c
#include "Cosmeron/Modules/Random/Random.h"
~~~

The umbrella header includes all subcomponents:

- `Modules/Random/Mixer/Mixer.h`
- `Modules/Random/Entropy/Entropy.h`
- `Modules/Random/Engine/Engine.h` (`Lcg`, `Pcg`, `Romu`, `Sfc`, `Splitmix`, `WyRand`, `Xoroshiro`, `Xoshiro`)
- `Modules/Random/Source/Source.h`
- `Modules/Random/Distribution/Distribution.h`
- `Modules/Random/Shuffle/Shuffle.h`
- `Modules/Random/Quick/Quick.h`

---

# Overview

| Subcomponent | DSL Entities | Responsibility |
| --- | --- | --- |
| `Common` | `STRUCT(EngineDescriptor)`, `STRUCT(EntropyPool)`, `STRUCT(Source)` | Shared POD descriptors, entropy pool state, and random source state. |
| `Mixer` | `PACKAGE(Mixer)` | 64-bit bit mixers (`Jenkins`, `Knuth`, `Murmur3`, `Splitmix64`, `Stafford`, `Wang`, `WyHash`, `Xorshift`). |
| `Entropy` | `PACKAGE(EntropyPool)`, `PACKAGE(Entropy)` | OS CSPRNG (`System`) and portable entropy collection (`Address`, `Clock`, `Jitter`, `Thread`, `Time`, `Collect`). |
| `Engine` | `PACKAGE(<Engine>)`, `STRUCT(<Engine>State)` | 8 PRNG engines with `Seed`, `Next`, and `Descriptor`. |
| `Source` | `PACKAGE(Source)` | Stateful PRNG lifecycle (`Init`, `InitWithState`, `InitSystem`, `Reseed`, `NextU64`, `Destroy`). |
| `Distribution` | `PACKAGE(Distribution)` | Unbiased bounded `U64`, `I64`, `F64`, `F64Range`, `Bool`, and `Bytes` generation. |
| `Shuffle` | `PACKAGE(Shuffle)` | Fisher-Yates array shuffling (`ArrayFromSource`, `Array`). |
| `Quick` | `PACKAGE(Quick)` | One-shot convenience generators (`U64`, `U64FromSeed`, `RangeU64`, `RangeI64`, `F64`, `Bool`). |

`FunctionTable` emission can be disabled globally via `RANDOM_DISABLE_FUNCTION_TABLE` or per target via `RANDOM_<TARGET>_DISABLE_FUNCTION_TABLE`.
