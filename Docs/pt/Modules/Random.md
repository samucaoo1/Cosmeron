# Random

O módulo **Random** fornece geradores pseudoaleatórios em C11 sem dependências externas, mixers de 64 bits, coleta de entropia da plataforma, fontes com estado, distribuições limitadas para inteiros/reais/booleanos, embaralhamento Fisher-Yates e helpers rápidos construídos sobre a Cosmic DSL para alvos nativos e WebAssembly (`WASI` / `Emscripten`).

## Cabeçalhos

~~~c
#include "Cosmeron/Modules/Random/Random.h"
~~~

O cabeçalho guarda-chuva inclui todos os subcomponentes:

- `Modules/Random/Mixer/Mixer.h`
- `Modules/Random/Entropy/Entropy.h`
- `Modules/Random/Engine/Engine.h` (`Lcg`, `Pcg`, `Romu`, `Sfc`, `Splitmix`, `WyRand`, `Xoroshiro`, `Xoshiro`)
- `Modules/Random/Source/Source.h`
- `Modules/Random/Distribution/Distribution.h`
- `Modules/Random/Shuffle/Shuffle.h`
- `Modules/Random/Quick/Quick.h`

---

# Visão Geral

| Subcomponente | Entidades DSL | Responsabilidade |
| --- | --- | --- |
| `Common` | `STRUCT(EngineDescriptor)`, `STRUCT(EntropyPool)`, `STRUCT(Source)` | Descritores POD compartilhados, pool de entropia e estado da fonte aleatória. |
| `Mixer` | `PACKAGE(Mixer)` | Mixers de 64 bits (`Jenkins`, `Knuth`, `Murmur3`, `Splitmix64`, `Stafford`, `Wang`, `WyHash`, `Xorshift`). |
| `Entropy` | `PACKAGE(EntropyPool)`, `PACKAGE(Entropy)` | CSPRNG do SO (`System`) e coleta portátil de entropia (`Address`, `Clock`, `Jitter`, `Thread`, `Time`, `Collect`). |
| `Engine` | `PACKAGE(<Engine>)`, `STRUCT(<Engine>State)` | 8 motores PRNG com `Seed`, `Next` e `Descriptor`. |
| `Source` | `PACKAGE(Source)` | Ciclo de vida de fontes PRNG (`Init`, `InitWithState`, `InitSystem`, `Reseed`, `NextU64`, `Destroy`). |
| `Distribution` | `PACKAGE(Distribution)` | Geração uniforme sem viés (`U64`, `I64`, `F64`, `F64Range`, `Bool`, `Bytes`). |
| `Shuffle` | `PACKAGE(Shuffle)` | Embaralhamento Fisher-Yates (`ArrayFromSource`, `Array`). |
| `Quick` | `PACKAGE(Quick)` | Geradores rápidos (`U64`, `U64FromSeed`, `RangeU64`, `RangeI64`, `F64`, `Bool`). |

A emissão de `FunctionTable` pode ser desabilitada globalmente via `RANDOM_DISABLE_FUNCTION_TABLE` ou por alvo via `RANDOM_<ALVO>_DISABLE_FUNCTION_TABLE`.
