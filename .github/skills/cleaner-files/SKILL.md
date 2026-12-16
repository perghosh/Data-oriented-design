---
name: cleaner-tags
description: Use when searching for AI-marked code, critical code, TODOs, deprecated code, optimized code, notes, or project tasks. Triggers on "find TODOs", "critical code", "deprecated code", "what needs attention", "find notes", "optimized code", "AI marked", "@AI", "@CRITICAL", "@TODO", "@DEPRECATED". Uses structured tags in comments.
---

# Tag-based search with cleaner

The codebase uses structured tags in comments to mark code that needs
special attention inside comment areas. `--segment comment` matches
the full line in both cases, no special handling is needed.

## Tag reference

| Tag | Placement | Meaning | AI action |
|---|---|---|---|
| `@AI` | Own line or end-of-line | Essential code for AI understanding | **Read first** when orienting |
| `@CLASS` | Own comment line above class | Class or struct declaration | Use for class orientation |
| `@CRITICAL` | Own comment line | Critical code section | Be extra careful when modifying |
| `@NOTE` | Own comment line | Important context | Read surrounding code first |
| `@OPTIMIZED` | Own comment line | Performance-optimized code | Do NOT "improve" without request |
| `@DEPRECATED` | Own comment line | Code no longer in use | Avoid; suggest alternatives |
| `@TODO` | Own comment line | Task to complete | Mention in review, do not auto-fix |
| `@API` | Own comment line | Method or method group | Use for API documentation |
| `@PROJECT` / `@TASK` | Own comment line | Project management | For task tracking |

## Find AI-marked code

`@AI` marks important classes and methods. 

    & 'cleaner' list "*.h;*.hpp" -R --pattern "@AI" --segment comment --max 100 -llm --current-directory "<folder>"

### @AI field reference

| Field | Meaning | Example |
|---|---|---|
| `[tag: gd, ...]` | `gd` prefix means "core library"; the rest is the specific domain | `[tag: gd, arguments]` |
| `[tag: ...]` | Domain tags, comma-separated (without `gd` prefix for project code) | `[tag: table, dto]` |
| `[llm: core]` | Essential code — read first | `[llm: core]` |
| `[llm: context]` | Important in a specific context — see `[summary:]` for trigger | `[llm: context]` |
| `[llm: normal]` | Regular code — read when relevant (default if missing) | `[llm: normal]` |
| `[llm: edge]` | Edge case — only when debugging or reviewing | `[llm: edge]` |
| `[llm: ignore]` | Not relevant for AI | `[llm: ignore]` |
| `[summary: ...]` | For `core`: description. For `context`: description + trigger | `[summary: Read when adding a CLI option.]` |

### Context-level code

`[llm: context]` marks code that is important in a specific situation but not
central to the codebase. The `[summary:]` field should say **both** what the
code does **and** when to read it:

    // @AI [tag: terminal, options] [llm: context] [summary: Initializes CLI options. Read when adding a command or option.]
    void Application::InitializeApplicationOptions_s(...)

Read `context`-level code when the trigger in `[summary:]` matches your task.
Otherwise, skip it.

### Multiple @AI markers

A class can have `@AI` both as a comment above it and at the end of its
declaration line:

    // @AI [tag: gd, arguments] [llm: core]
    class arguments // @AI [tag: arguments, dictionary] [llm: core]

The first marks the group or section; the second marks the class itself.

### Same class name, different files

A class name can appear in multiple files with different `[tag:]` values:

    gd_table_arguments.h:156 - class table // @AI [tag: table, dto]
    gd_table_table.h:133    - class table // @AI [tag: table, member]

The `[tag:]` field distinguishes them. Check the tag before assuming
which class is meant.

## Find code that needs attention

    & 'cleaner' list "*.h;*.cpp" -R --pattern "@CRITICAL;@NOTE;@OPTIMIZED;@DEPRECATED" --segment comment --max 100 -llm --current-directory "<folder>"

## Find TODOs

    & 'cleaner' list "*.h;*.cpp" -R --pattern "@TODO" --segment comment --max 200 -llm --current-directory "<folder>"

## See the code a tag refers to

Tags on their own comment line (e.g. `@TODO`, `@CRITICAL`, `@NOTE`) sit
*above* the code they describe. To see that code, add `--context 0,5`:

    & 'cleaner' list "*.h;*.cpp" -R --pattern "@TODO" --context 0,5 --segment comment --max 200 -llm --current-directory "<folder>"

## Filter on field value (requires regex)

    & 'cleaner' list "*.h;*.hpp" -R --rpattern "@CLASS.*\[pattern:.*facade.*\]" --segment comment --max 100 -llm --current-directory "<folder>"

Use `--rpattern` only when you need to match a tag AND a field value.
For tag names alone, use `--pattern`.

## Command syntax

All commands run in PowerShell. Use one line per command, or use a backtick
(`` ` ``) at the end of each line for line continuation. Do NOT use `^` —
that is CMD syntax and will fail in PowerShell.

## Rules

1. Use `--segment comment` for all tag searches — it matches both own-line
   and end-of-line comments.
2. Use `--pattern` for tag names; use `--rpattern` only for field-value filters.
3. Add `--context 0,5` when you need to see the code below a tag.
4. Use `-llm` — it shows the full line, including the entire `[summary:]`
   field. Without `-llm`, long lines are truncated.
5. `@AI [llm: core]` means: read first. `[llm: context]` means: read only when
   the trigger in `[summary:]` matches your task. `[llm: ignore]` means: skip.
6. `@CRITICAL` means: be careful. Do not modify without explicit request.
7. `@OPTIMIZED` means: deliberately written this way. Do not "improve" it.
8. `@DEPRECATED` means: no longer used.
9. `@TODO` is a reminder, not a bug.
10. Always set `--current-directory` and `--max`.
11. For file/class overview, use `cleaner-files` instead — this skill is for
    action signals only. For methods and members, use `cleaner-search`.