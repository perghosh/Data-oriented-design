---
name: cleaner-search
description: Search C++ declarations, definitions, members, types, includes, macros, namespaces, and call sites with cleaner's code segment and regex matching.
---

# Searching with cleaner

Use `cleaner` instead of `rg`/`grep` or reading whole directories. Run one **single-line** PowerShell command (never `^`; use `` ` `` only if needed).

## Workflow & scope

1. **Named file (< ~1000 lines):** Read it directly with `view` instead of searching it with `cleaner`.
2. **Known symbol in a known file:** Omit `-R`, set `--current-directory` to that file's folder, and run `--pattern "<exact-symbol>"`.
3. **Unknown location:** Search only the smallest relevant subfolder (never the repository root or `external/gd` as a first query) with `--max 10`.
4. **Refining:** Add `--context` (e.g., `-3,8` for declarations, `0,6` for calls) only after the first query confirms the right file.
5. **Fallback:** If 1–2 focused queries fail, stop searching and read the target header directly with `view`. Never broaden to `*.h;*.cpp` across a large tree.

*If unsure of flags, run `& 'cleaner' help list -llm` alone—never chain it with a search.*

## Base commands

Known file:
`& 'cleaner' list "<file.h>" --pattern "<symbol>" --segment code --max 10 --max-output-size 8000 -llm --current-directory "<file-dir>"`

Narrow subfolder:
`& 'cleaner' list "<small-glob>" -R --rpattern "<exact-regex>" --segment code --max 10 --max-output-size 8000 -llm --current-directory "<small-folder>"`

## Regex patterns

| Target | `--filter` | `--rpattern` |
|---|---|---|
| Methods / functions | `"*.h;*.cpp"` | `^\s*(?:template\s*<[^>]*>\s*)?(?:[\w:<>,\s*&*]+?)\s+(\w+)\s*\([^;]*$` |
| Member variables (`m_`) | `"*.h;*.hpp"` | `^\s*[\w:<>,\s*&*]+\s+(m_\w+)\s*[;{=]` |
| `class` / `struct` | `"*.h;*.hpp"` | `^\s*(?:class|struct)\s+(\w+)` |
| `enum` | `"*.h;*.hpp"` | `^\s*enum(?:\s+class)?\s+(\w+)` |
| `#include` / `#define` | `"*.h;*.cpp"` | `^\s*#(?:include|define)\s+[<"]?(\w+)` |
| `using` / `typedef` | `"*.h;*.hpp"` | `^\s*(?:using|typedef)\s+(.+?)\s*;` |
| `assert` calls | `"*.cpp"` | `\bassert\s*\(` |
| Namespaces | `"*.h;*.cpp"` | `^\s*namespace\s+(\w+)` |

## Rules & quirks
- **Required flags:** Always pass `--current-directory`, `-llm`, `--segment code`, `--max N` (10 first, 20 narrow, max 50 fallback), and `--max-output-size 8000`.
- **Too many hits (20+):** Immediately narrow scope (`exact file -> exact symbol -> declaration`). Never compensate with another broad search.
- **Patterns:** `--pattern` is literal (`;` = OR). `--rpattern` is Boost.Regex; repeat `--rpattern` for multiple patterns (`--match-all` = AND). Use `-files-only` first when locating files across a folder.
- **Noise:** Ignore `"Find in files: ..."` lines and exit code `-1`; judge by actual output.

## Reuse-heavy codebase rules
- **Owner & declaration first:** Identify the owning namespace/class/header and inspect its declaration before searching call sites.
- **Ambiguous names:** Generic names (`append`, `get`, `set`, `convert`, `common_construct`, `to_string`) hit unrelated helpers. Always scope them to a specific file or class.
- **Check existing helpers:** Before writing new templates or wrappers, verify nothing equivalent exists in the owning layer, `external/gd/`, or the standard library.
