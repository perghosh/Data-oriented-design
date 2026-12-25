---
name: cleaner-tags
description: Search structured comment tags (@AI, @CLASS, @CRITICAL, @NOTE, @OPTIMIZED, @DEPRECATED, @TODO, @DEBUG, @API, @PROJECT/@TASK) with cleaner --segment comment.
---

# Tag-based search with cleaner

Use `cleaner` with `--segment comment` to read comment tags (matches both own-line and end-of-line comments)[cite: 9]. Always scope `--current-directory` to the narrowest relevant subtree and set `--max`[cite: 8, 9]. Run single-line in PowerShell (use `` ` `` only if continuing lines; never `^`)[cite: 9].

## Tags
| Tag | Placement | Action |
|---|---|---|
| `@AI` | Own line or EOL | Read first when orienting (`[llm: core]` first, `[llm: context]` if trigger matches, skip `[llm: ignore]`)[cite: 9] |
| `@CLASS` | Above class/struct | Class/struct orientation[cite: 9] |
| `@CRITICAL` | Own line | Modify only with extra care / explicit request[cite: 9] |
| `@NOTE` | Own line | Read surrounding code before editing[cite: 9] |
| `@OPTIMIZED` | Own line | Do not "improve" unless requested[cite: 9] |
| `@DEPRECATED` | Own line | Avoid; suggest alternatives[cite: 9] |
| `@TODO` | Own line | Mention in review; do not auto-fix[cite: 9] |
| `@DEBUG` | Own line | Ignore in production tasks[cite: 9] |
| `@API` | Own line | API docs context[cite: 9] |
| `@PROJECT` / `@TASK` | Own line | Task tracking[cite: 9] |

## `@AI` fields
- `[tag: gd, ...]` = `gd` core library + domain; `[tag: ...]` = project domain tags[cite: 9].
- `[llm:]`: `core` (read first), `context` (read if `[summary:]` trigger matches), `normal` (default), `edge` (debugging/review), `ignore` (skip)[cite: 9].
- Multiple `@AI` markers: group/section comment above + declaration EOL marker can coexist; disambiguate same-named classes by `[tag:]` and file path[cite: 9].

## Commands
- Orientation: `cleaner list "*.h;*.hpp" -R --pattern "@AI" --segment comment --max 100 -llm --current-directory "<folder>"`[cite: 9]
- Risk/status: `cleaner list "*.h;*.cpp" -R --pattern "@CRITICAL;@NOTE;@OPTIMIZED;@DEPRECATED" --segment comment --max 100 -llm --current-directory "<folder>"`[cite: 9]
- TODOs + code below: `cleaner list "*.h;*.cpp" -R --pattern "@TODO" --context 0,5 --segment comment --max 200 -llm --current-directory "<folder>"`[cite: 9]
- Field filter: `cleaner list "*.h;*.hpp" -R --rpattern "@CLASS.*\[pattern:.*facade.*\]" --segment comment --max 100 -llm --current-directory "<folder>"`[cite: 9]

Use `-llm` so `[summary:]` is not truncated; ignore progress lines and `-1` exit codes; do not reformat unrelated lines or right-aligned `assert`s[cite: 8, 9].