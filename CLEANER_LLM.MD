# CLEANER_LLM.MD — How to use cleaner.exe effectively

This file is for LLM assistants working in this repository. It explains how to use
`C:\Tools\cleaner.exe` for code searching and file listing in a token-efficient way.

**Prime rule:** use cleaner for ALL code searching and file listing instead of reading
whole files, guessing, or using PowerShell `dir` / `Get-ChildItem`. Read whole files
only at the end, for the few files that the search chain has identified as important.

## Before first use in a chat

Run the help for the subcommand you plan to use and follow its output. Do not guess
option names; unknown options print help and `ERROR: Unknown option`.

```
C:\Tools\cleaner.exe help list -llm
C:\Tools\cleaner.exe help count -llm
C:\Tools\cleaner.exe help dir -llm
```

(`help list` also covers `find`.)

## The four subcommands

| Subcommand | Purpose | Output |
|---|---|---|
| `list` | Single-line matches (names, calls, declarations) | `path:line - [text]` |
| `find` | Patterns spanning multiple lines (same options as `list`) | `path:line - [text]` |
| `count` | Matches per file — SCOPING ONLY, where and how often | table with counts per file |
| `dir` | List files (folders are not listed) | `Current Directory:` line + relative paths |

Workflow: use `count` or `dir` first to scope down (which files matter, how heavily),
then `list` or `find` to get the exact lines, then `--context` to understand the code,
and only then read whole files if still needed.

## Syntax

```
cleaner.exe <subcommand> "<filter>" [options] --current-directory "<folder>" [options] -llm
```

- **Filter is the first positional argument**: file wildcards separated by `;`,
  e.g. `"*.h;*.cpp"`, `"CMakeLists.txt"`, `"CLI*.cpp"`. All files if omitted.
  Use `--filter` only if the filter cannot be first.
- `--pattern "<text>"` — literal text; several values separated by `;`.
- `--rpattern "<regex>"` — Boost.Regex (Perl syntax; supports lookarounds/backreferences).
  Repeat `--rpattern` for several expressions. Keep patterns specific to avoid backtracking.
  **`--rpattern` works with `list`, `find`, `count`, AND `dir`.**
- `--current-directory "<folder>"` — required search root.
- `-R` — include subfolders. Without it only the top folder is searched.
  `--recursive N` limits depth (default 16).
- `--max N` for `list`/`find`/`dir`, `--page-size N` (+ `--page N`) for `count`.
  Always bound output; start small and narrow the pattern instead of raising `--max`.
- `-llm` on every command: output adapted for LLMs, match lines marked with `>`.
- `--ignore "bin;obj;.vs;build;out"` — skip folders by name; important in `-R` searches
  of this repository.

## Path format matters — use quoted backslashes

Both path styles work, but the OUTPUT differs:

| `--current-directory` | Result paths in output |
|---|---|
| `"C:\dev\home\DOD\external\gd\expression"` (backslashes, quoted) | **relative** to the search root, e.g. `\expression\gd_expression_token.h:250` or just `gd_expression_token.h:250` |
| `"C:/dev/home/DOD/external/gd/expression"` (forward slashes) | **full absolute path repeated on every line** |

cleaner normalizes the given path and only strips the search-root prefix when the string
matches the canonical backslash form. Use the **backslash form, in double quotes**:
it is the intended usage and saves ~50-60 characters per result line (token efficiency).

Shell quoting caveats:
- **PowerShell:** `& 'C:\Tools\cleaner.exe' list ...` — fine as-is.
- **cmd.exe / bash-like shells:** ALWAYS double-quote paths containing backslashes
  (`"C:\dev\home\DOD"`). Unquoted backslashes are eaten as escape characters and the
  path collapses (e.g. `C:devhomeDOD`). Forward slashes work unquoted there.

## Key options for understanding code

- `--context N` — show N lines AFTER each match.
- `--context S,N` — show N lines starting at offset S. **Negative S starts BEFORE the
  match**, e.g. `--context -2,5` reads the comment above a definition. Most important
  methods in this repository (especially in gd) have a comment above them; use negative
  context offsets to learn the contract before editing.
- `--segment code|comment|string|all` — default `code` SKIPS comments and strings.
  Use `--segment comment` to find things documented in comments (e.g. `@TASK` tags),
  `--segment string` to find string literals.
- `--word` — whole words only. `--icase` — ignore case.
- `--match-all` — line must match ALL patterns (default: any pattern).
- `--sort <column>` for `dir`: `name|size|date`; `--sort` for `count` columns.

## Output format and quirks

- `list`/`find` lines: `path:line - [text]`. With `-llm`, match lines are marked with `>`.
- `dir` (-llm): a `Current Directory:` line, then paths RELATIVE to it.
  Full path = Current Directory + `\` + entry.
- **The exit code is often -1 even when the output is correct.** Judge success from
  the output, not the exit code.
- "ERROR: No files found" usually means the FILTER matched no files (check wildcard and
  whether the filter/pattern arguments were swapped), not that the search failed.

## Chained investigation scenarios (recommended workflow)

Chain commands from coarse to fine; each step narrows the candidate set so the next
step costs fewer tokens.

**Scenario 1 — "Where is feature X used, and how?"**
1. `count` with the term over `"*.h;*.cpp" -R` → which files use it, how often (scope).
2. `list` on the top files with `--context -2,5` → exact lines + comments above definitions.
3. Read only the 1-2 files that matter.

**Scenario 2 — "Which files even contain this string?"**
`dir "*.cpp" -R --pattern "<string>"` → only file NAMES are listed (no lines).
Combine with `--rpattern` for regex file filtering. Then pick targets for `list`/`find`.

**Scenario 3 — "Find a declaration and its documentation."**
`list "gd_*.h" -R --rpattern "^\s*(struct|class)\s+\w+" --context -5,3 -llm`
→ negative context shows the Doxygen/comment block above each declaration.

**Scenario 4 — "What is TODO / @TASK in comments only?"**
`list "*.cpp" -R --pattern "@TASK" --segment comment --max 30 -llm`
→ comment segment skips code, so only tagged documentation matches.

**Scenario 5 — "Map the project layout."**
`dir "*" -R --ignore "build;out;.vs;.git" --sort date --max 200 -llm`
→ newest files first; avoid `-R` without a filter in large trees.

## Repository-specific tips

- `external/gd/` is the shared GD library (core). `source/`, `target/` are app code.
- Exclude build output from recursive searches: `--ignore "build;out;.vs;.git;.cache"`.
- CMake target names are set via variables (`set(TARGET_NAME_ "http")`), so searching
  for a target name only works in the `set(...)` lines; search `CMakeLists.txt` files
  with filter `"CMakeLists.txt"` for `add_executable`/`add_library` instead.
- Hungarian notation is used throughout (see `.github/copilot-instructions.md`);
  prefixes (`b`, `i`, `u`, `d`, `p`, `e`, `string`, `it`) are reliable type indicators
  when a declaration is out of sight.
- Search tags exist in comments: `tagname [tag: context_words] [summary: ...]`.
  Use `--segment comment` to find them.

## Quick reference — most used invocations

```
:: scope: where and how often
C:\Tools\cleaner.exe count "*.h;*.cpp" -R --pattern "gd::variant" --current-directory "C:\dev\home\DOD" --ignore "build;out;.vs" -llm

:: exact lines with surrounding code and the comment above
C:\Tools\cleaner.exe list "gd_expression*.h" -R --rpattern "calculate_s" --context -2,6 --current-directory "C:\dev\home\DOD\external\gd" --max 20 -llm

:: which files contain a string (names only)
C:\Tools\cleaner.exe dir "*.cpp" -R --pattern "benchmark_add" --current-directory "C:\dev\home\DOD" --max 50 -llm

:: multi-line pattern (e.g. a method signature and its body start)
C:\Tools\cleaner.exe find "*.cpp" -R --rpattern "void\s+\w+::\w+\([^)]*\)\s*\{" --current-directory "C:\dev\home\DOD" --max 20 -llm
```
