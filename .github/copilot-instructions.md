## Search & reuse
1. **Search first:** Use `cleaner` (`cleaner-search` / `cleaner-tags` skills) scoped with `--current-directory "<subtree>"` before reading whole files. If unsure of options, run `cleaner help <list|count|dir|find> -llm`. If `cleaner` fails/returns empty, widen one layer or `view` the header directly.
2. **Hungarian search shortcut:** Variables encode lowercase type before a PascalCase noun (`tableUser`, `m_ptableCsd`). Find all instances of a type via regex `\b(?:m_p?|p)?<typename>[A-Z]\w*`.
3. **Reuse order:** Existing layer/repo helpers -> `external/gd/` -> stdlib. Inspect declarations and call sites first; never edit unrelated `external/` code.
4. **Before editing C++:** Load the `cpp-style` skill for naming, formatting, and Doxygen rules.

## Core rules & builds
- **Minimal scope:** Edit only what is requested. Do not rename, refactor, or add speculative abstractions.
- **Layered trust:** Validate at outer/public boundaries only. Do NOT add redundant null-checks, `assert`s, fallbacks, or `try/catch` in inner helpers unless asked.
- **Single-target builds:** Build only the modified target (e.g., MSBuild `/t:TargetName` or CMake `--target <name>`). Never build the full solution or run tests unless asked.
