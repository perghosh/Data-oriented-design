## Search & reuse order
1. Search with `cleaner` (`cleaner-search` / `cleaner-tags` skills) before reading whole files or guessing, **always scoped with `--current-directory "<subtree>"`** so large multi-target repos don't flood context with unrelated targets or noise[cite: 1, 2, 3, 5, 7, 8]. On first use in a session or if unsure of options, run `cleaner help <list|count|dir|find> -llm` (works on `PATH`; use `& 'cleaner'` only if needed)[cite: 1, 5, 7, 8]. If `cleaner` returns empty or errors, widen only to the parent layer or inspect the target header directly[cite: 8].
2. Reuse in this order: existing layer/repo helpers -> `external/gd/` types/utilities -> standard library. Do not duplicate existing logic or edit unrelated `external/` code.
3. Inspect declarations and call sites before using APIs; ask if requirements are ambiguous.

## Priority, layers & anti-bloat
1. **Correctness first:** Never break public behavior or existing APIs for style.
2. **Layered trust (no redundant guards):** Validate at outer/public boundaries[cite: 8]. Inner/private layers and helpers may assume preconditions already hold—do NOT add extra null-checks, `assert`s, fallback branches, or `try/catch` blocks unless requested[cite: 1, 8].
3. **Minimal scope:** Edit only what is requested. Do not rename identifiers, refactor surrounding code, or add speculative abstractions.
4. **Single-target builds:** Build only the modified target/project (e.g., MSBuild `/t:TargetName` or CMake `--target <name>`). Do not build the full solution or run tests unless asked.

## Naming (Hungarian variables, no Hungarian methods/types)
- **Variables, params, structured bindings, members:** Hungarian notation with full, searchable domain words (no lazy truncations like `msg`, `cnt`, `sessId`). New domain nouns are fine; match prefixes to actual declared/deduced types (`auto` follows the real return type, not assumed semantics).
  - Prefixes: `b` (`bool`), `i` (signed int / `char`), `u` (unsigned / `size_t`), `d` (floating-point), `p` (pointer/smart pointer), `e` (enum), `string` (`std::string`/`std::string_view`), `it` (iterator), lowercase container/type name for others (e.g., `vectorSignalNames`).
  - Members: `m_` before the type prefix (`m_ptableCsd`, `m_uRowCount`).
  - Suffixes (never `g_`/`s_` prefixes): `_s` (static), `_g` (global), `_d` (debug), `_i` (interface).
  - Narrow exceptions: trivial loop `i`/`u`, short `it`, rare throwaway trailing `_`.
- **Methods & types (no Hungarian):** `external/gd/` -> `lowercase_with_underscores` in namespace; corporate/lib -> `PascalCase` methods, `CPascalCase` classes in namespace; app target -> `PascalCase` methods, `CPascalCase` classes, no namespace; tests/playcode -> match surrounding file.

## C++ formatting, column asserts & docs
- Match surrounding file indentation (3 spaces in `external/gd/`), `if( condition )`, Allman braces (short single statement may stay on one line), and explicit boolean comparisons where the file uses them.
- Do not wrap single expressions just to shorten them, and do not reformat unrelated lines.
- **Right-column `assert`:** Keep existing `assert(...)` placement at the right-hand margin on `{` lines (around col 96-100 in `Csd` methods). When adding a new `assert`, match the nearest `assert` column in that file—or leave a short comment/flag if uncertain rather than guessing.
- Add Doxygen (`@brief`, `@param`, `@return`, `@tparam`, plus `@code`/`@endcode` for complex APIs) on new/modified non-trivial functions; use `///<` for members; preserve `[tag: ...]` and `[summary: ...]` markers.