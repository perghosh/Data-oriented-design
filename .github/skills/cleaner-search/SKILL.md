---
name: cleaner-search
description: Use when searching for C++ methods, functions, member variables (m_ prefixed), type declarations, or other code structures. Triggers on "find methods", "list methods", "find m_ variables", "locate function", "list types", "find class", "find struct", "find enum". Uses cleaner list with --segment code so comments and strings are already stripped.
---

# Searching with cleaner

Use `cleaner` for ALL code searching. Do NOT read whole files or guess.
`cleaner` strips comments and strings by default (`--segment code`), so matches
inside comments or string literals are already excluded.

## The base command

Every search uses the same base command. Only `--rpattern` (and sometimes
`--context` or `--filter`) changes:

    & 'cleaner' list "<filter>" -R ^
        --rpattern "<regex>" ^
        --segment code --max <N> -llm ^
        --current-directory "<folder>"

Where:
- `<filter>`   — file wildcards, e.g. `"*.h;*.cpp"`
- `<regex>`    — the pattern for what you are looking for (see table below)
- `<N>`        — max matches, start with `50`, raise only if needed
- `<folder>`   — the folder to search in

## What to search for — pick the regex

| What you want | `--filter` | `--rpattern` |
|---|---|---|
| Methods / functions | `"*.h;*.cpp"` | `^\s*(?:template\s*<[^>]*>\s*)?(?:[\w:<>,\s*&*]+?)\s+(\w+)\s*\([^;]*$` |
| Member variables (`m_`) | `"*.h;*.hpp"` | `^\s*[\w:<>,\s*&*]+\s+(m_\w+)\s*[;{=]` |
| Types (class/struct/enum) | `"*.h;*.hpp"` | `^\s*(?:class\|struct\|enum(?:\s+class)?)\s+(\w+)` |
| `#include` directives | `"*.h;*.cpp"` | `^\s*#include\s*[<"]([^>"]+)[>"]` |
| `#define` macros | `"*.h;*.cpp"` | `^\s*#define\s+(\w+)` |
| `using` / `typedef` | `"*.h;*.hpp"` | `^\s*(?:using\s+\w+\s*=\|typedef\s+.+?\s+(\w+)\s*;)` |
| `assert` calls | `"*.cpp"` | `\bassert\s*\(` |
| Namespace openings | `"*.h;*.cpp"` | `^\s*namespace\s+(\w+)` |

## Common variations

**See the comment above a match** — add `--context -3,8`:

    --context -3,8

This shows 3 lines before and 8 lines after, which captures the
`/** ... */` block that documents a method or type.

**Find usages instead of declarations** — drop the `[;{=]` anchor
from the member-variable regex, or drop `[^;]*$` from the method regex.

**Find in a single file** — set `<filter>` to the filename and drop `-R`:

    & 'cleaner' list "gd_table_column-buffer.h" ^
        --rpattern "..." --segment code --max 50 -llm ^
        --current-directory "<folder>"

## Rules

1. Always set `--current-directory` to the folder you want to search.
2. Always set `--max` to bound output. Start small (`50`), raise only if needed.
3. Use `-R` to include subfolders.
4. Use `-llm` on every call.
5. Progress lines ("Find in files: ...") are noise. Exit code `-1` is normal —
   judge success by the output, not the exit code.
6. If a search returns nothing, narrow the pattern or check the filter
   before raising `--max`.
7. The regexes are approximations — they may match function calls inside
   method bodies. If results look wrong, add `--context 0,1` to inspect.