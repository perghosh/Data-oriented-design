---
name: cleaner-search
description: Use to search C++ methods, functions, m_ members, types, includes, macros, or asserts with cleaner --segment code.
---

# Searching with cleaner

Prefer `cleaner` for code structure searches instead of reading whole files. Run as a **single line** in PowerShell (never use `^` for line continuation; use `` ` `` only if needed).

First use in a chat: run `& 'cleaner' help <list|count|dir> -llm` (`list` covers `find`).

## Base command
`& 'cleaner' list "<filter>" -R --rpattern "<regex>" --segment code --max 50 -llm --current-directory "<folder>"`

## Regex patterns
| Target | `--filter` | `--rpattern` |
|---|---|---|
| Methods / functions | `"*.h;*.cpp"` | `^\s*(?:template\s*<[^>]*>\s*)?(?:[\w:<>,\s*&*]+?)\s+(\w+)\s*\([^;]*$` |
| Member variables (`m_`) | `"*.h;*.hpp"` | `^\s*[\w:<>,\s*&*]+\s+(m_\w+)\s*[;{=]` |
| Types (`class`/`struct`/`enum`) | `"*.h;*.hpp"` | `^\s*(?:class\|struct\|enum(?:\s+class)?)\s+(\w+)` |
| `#include` | `"*.h;*.cpp"` | `^\s*#include\s*[<"]([^>"]+)[>"]` |
| `#define` | `"*.h;*.cpp"` | `^\s*#define\s+(\w+)` |
| `using` / `typedef` | `"*.h;*.hpp"` | `^\s*(?:using\s+\w+\s*=\|typedef\s+.+?\s+(\w+)\s*;)` |
| `assert` calls | `"*.cpp"` | `\bassert\s*\(` |
| Namespaces | `"*.h;*.cpp"` | `^\s*namespace\s+(\w+)` |

## Rules & quirks
- Always pass `--current-directory`, `-R` (omit for single file), `-llm`, and `--max N` (`--page-size N` for `count`).
- Use `--context -3,8` to include doc comments above definitions; `--context 0,1` to verify noisy matches.
- Ignore `"Find in files: ..."` lines and exit code `-1`; judge success by output.