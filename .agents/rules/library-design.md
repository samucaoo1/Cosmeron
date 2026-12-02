# Library Design Guardrail

- **Cosmeron is a reusable C11 library, not an end-user application.**
- Never classify public APIs, types, structs, or helper functions as "unused" or "dead code", and never recommend removing them, solely because they have no internal call sites within this repository.
- When evaluating public helpers (e.g. `Pack`/`Unpack` or convenience constructors), focus on API ergonomics, zero-overhead compliance (`NO_FUNCTION_TABLE` / `static inline` when appropriate), ABI/padding safety, and contract consistency—not whether the repo itself calls them.
