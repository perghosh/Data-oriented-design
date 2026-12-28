---
name: cleaner-search
description: Search C++ declarations, definitions, members, types, includes, macros, namespaces, and call sites with cleaner's code segment and regex matching.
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
| `class` | `"*.h;*.hpp"` | `^\s*class\s+(\w+)` |
| `struct` | `"*.h;*.hpp"` | `^\s*struct\s+(\w+)` |
| `enum` | `"*.h;*.hpp"` | `^\s*enum(?:\s+class)?\s+(\w+)` |
| `#include` | `"*.h;*.cpp"` | `^\s*#include\s*[<"]([^>"]+)[>"]` |
| `#define` | `"*.h;*.cpp"` | `^\s*#define\s+(\w+)` |
| `using` | `"*.h;*.hpp"` | `^\s*using\s+\w+\s*=\s*(.+?)\s*;` |
| `typedef` | `"*.h;*.hpp"` | `^\s*typedef\s+.+?\s+(\w+)\s*;` |
| `assert` calls | `"*.cpp"` | `\bassert\s*\(` |
| Namespaces | `"*.h;*.cpp"` | `^\s*namespace\s+(\w+)` |

## Rules & quirks
- Always pass `--current-directory`, `-R` (omit for single file), `-llm`, and `--max N` (`--page-size N` for `count`).
- Use `--context -3,8` to include doc comments above definitions; `--context 0,1` to verify noisy matches.
- Ignore `"Find in files: ..."` lines and exit code `-1`; judge success by output.
- **Multiple regexes:** repeat `--rpattern` (do NOT combine with `|`). By default, a line matches if any `--rpattern` matches; add `--match-all` to require every repeated regex to match on the same line; `--context` applies uniformly to all matches.
- Repeat `--rpattern` when you want to see which pattern matched. For different context per pattern, run separate `cleaner` calls.
- `--pattern` is literal text (`;` separates several, e.g. `"Start;Stop"`). `--rpattern` is Boost.Regex (repeat the option). Use `--pattern` for exact identifiers, `--rpattern` for structure.
