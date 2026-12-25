---
name: cleaner-tags
description: Search structured comment tags (@AI, @CLASS, @CRITICAL, @NOTE, @OPTIMIZED, @DEPRECATED, @TODO, @DEBUG, @API, @PROJECT/@TASK) with cleaner --segment comment.
---

# Tag-based search with cleaner

Use `cleaner` with `--segment comment` to read comment tags (matches both own-line and end-of-line comments). Always scope `--current-directory` to the narrowest relevant subtree and set `--max`. Run single-line in PowerShell (use `` ` `` only if continuing lines; never `^`).

## Tags
| Tag | Placement | Action |
|---|---|---|
| `@AI` | Own line or EOL | Read first when orienting (`[llm: core]` first, `[llm: context]` if trigger matches, skip `[llm: ignore]`) |
| `@CLASS` | Above class/struct | Class/struct orientation |
| `@CRITICAL` | Own line | Modify only with extra care / explicit request |
| `@NOTE` | Own line | Read surrounding code before editing |
| `@OPTIMIZED` | Own line | Do not "improve" unless requested |
| `@DEPRECATED` | Own line | Avoid; suggest alternatives |
| `@TODO` | Own line | Mention in review; do not auto-fix |
| `@DEBUG` | Own line | Ignore in production tasks |
| `@API` | Own line | API docs context |
| `@PROJECT` / `@TASK` | Own line | Task tracking |

## `@AI` fields
- `[tag: gd, ...]` = `gd` core library + domain; `[tag: ...]` = project domain tags.
- `[llm:]`: `core` (read first), `context` (read if `[summary:]` trigger matches), `normal` (default), `edge` (debugging/review), `ignore` (skip).
- Multiple `@AI` markers: group/section comment above + declaration EOL marker can coexist; disambiguate same-named classes by `[tag:]` and file path.

## Commands
- Orientation: `cleaner list "*.h;*.hpp" -R --pattern "@AI" --segment comment --max 100 -llm --current-directory "<folder>"`
- Risk/status: `cleaner list "*.h;*.cpp" -R --pattern "@CRITICAL;@NOTE;@OPTIMIZED;@DEPRECATED" --segment comment --max 100 -llm --current-directory "<folder>"`
- TODOs + code below: `cleaner list "*.h;*.cpp" -R --pattern "@TODO" --context 0,5 --segment comment --max 200 -llm --current-directory "<folder>"`
- Field filter: `cleaner list "*.h;*.hpp" -R --rpattern "@CLASS.*\[pattern:.*facade.*\]" --segment comment --max 100 -llm --current-directory "<folder>"`

Use `-llm` so `[summary:]` is not truncated; ignore progress lines and `-1` exit codes; do not reformat unrelated lines or right-aligned `assert`s.