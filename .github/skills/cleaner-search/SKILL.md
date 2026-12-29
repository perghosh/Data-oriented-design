---
name: cleaner-search
description: Search C++ declarations, definitions, members, types, includes, macros, namespaces, and call sites with cleaner's code segment and regex matching.
---

# Searching with cleaner

Prefer `cleaner` for code structure searches instead of reading whole files or guessing. Run one **single-line** PowerShell command (never use `^` for line continuation; use `` ` `` only if needed).

## Start narrow

1. If the task names a file or symbol, inspect that file or symbol first. Do not search the repository first.
2. If the location is unknown, search the smallest directory that can contain the answer:
   - one target folder or parent source folder, not the repository root;
   - one file or small file glob, not `*.h;*.cpp` across a large tree;
   - omit `-R` for a known file.
3. Start with `--max 10` or `--max 20`. Increase only after the first query proves the scope or expected pattern.
4. Prefer one exact `--pattern` or one exact structural `--rpattern`. Do not combine broad text and structure into the first query.
5. Stop after 1-2 focused queries. If they fail, inspect the target header directly rather than broadening to the whole repository.

First use in a chat, if unsure of options: run `& 'cleaner' help list -llm` alone (do not chain it with searches — help output is large and pushes results into temp files).

## Base command

Known small folder:

`& 'cleaner' list "<specific-file-or-small-glob>" -R --rpattern "<exact-regex>" --segment code --max 10 -llm --current-directory "<small-folder>"`

Known file:

`& 'cleaner' list "<file-name>" --pattern "<exact-symbol>" --segment code --max 10 -llm --current-directory "<file-directory>"`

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
- Always pass `--current-directory`, `-llm`, `--max N`, and `--segment code`.
- Use `-files-only` when you only need to know which files contain a pattern; then re-run on one file with `--context`.
- Omit `-R` for a known file. Use `-R` only for a small, known source subtree; never use it from the repository root as a first query.
- Add `--context` only after the first query confirms the match is relevant: `--context 0,6` for call-site context, `--context -3,8` for declarations with doc comments, `--context 0,1` to verify noisy matches. Never combine `--context` with a broad pattern.
- Use `--max 10` for a first query, `--max 20` for a confirmed narrow directory, and no more than `--max 50` for a final fallback. If output is truncated, narrow the glob or directory; do not raise the maximum.
- Ignore `"Find in files: ..."` lines and exit code `-1`; judge success by actual output.
- **Multiple regexes:** repeat `--rpattern` rather than combining independent alternatives with `|`. Use `|` only inside one pattern when the alternatives are one concept (e.g. `class|struct` for type keywords). By default a line matches if any `--rpattern` matches; `--match-all` requires every repeated pattern to match the same line.
- Repeat `--rpattern` only when line-by-line grouping matters. For different context per pattern, run separate cleaner calls.
- `--pattern` is literal text (`;` separates alternatives, e.g. `"Start;Stop"`). `--rpattern` is Boost.Regex (repeat the option). Use `--pattern` for exact identifiers, `--rpattern` for structure.

## Reuse-heavy codebases

This repository reuses types, templates, helpers, and method names aggressively. Many search hits may therefore refer to unrelated owners or call sites rather than the implementation relevant to the task.

Before and after searching, select the exact code identity:

- **Owner first:** identify the namespace, class, target, header, or subsystem that owns the symbol. For templates, trace the concrete template arguments at the call site before deciding which specialization is relevant.
- **Declaration before calls:** find the class/function declaration or definition first. Use call-site searches only after the owner is known.
- **Disambiguate by file:** prefer the implementation header or `.cpp` beside the known owner. Do not report every reuse; separate direct call sites from copied or templated infrastructure.
- **Context is more important than count:** inspect one complete declaration plus a few direct call sites. Do not use match count as evidence of which implementation applies.
- **Shared infrastructure warning:** names such as `append`, `get`, `set`, `convert`, `common_construct`, or `to_string` are likely ambiguous. Include an exact type/namespace and known file in the next query.
- **Reuse is not duplication:** before proposing new code, verify a helper or wrapper is not already supplied by the owning layer, `external/gd/`, or the standard library.

## Argument-selection checklist

Before calling cleaner, state the exact search target internally:

- **Known file:** filter is that file name, no `-R`, directory is the file's directory.
- **Known symbol:** use `--pattern "symbolName"` first, then a structure regex only if declaration shape is required.
- **Unknown symbol in few files:** use one structural regex with the exact header/cpp glob and small parent folder.
- **Call sites:** search the exact type/member name, then inspect only the returned files with context.
- **No useful result:** stop searching and read the known header or narrow folder directly. Do not expand to `external/gd`, repository root, or `*.h;*.cpp` by reflex.
 
## Output discipline

If cleaner returns 20+ matches, immediately reduce scope: exact filename -> exact symbol -> declaration line -> nearby context. Never compensate for a poor first query with another broad query.
