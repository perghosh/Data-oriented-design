# Cleaner.exe Documentation

## Introducing cleaner – A Fast, Focused Code Search Tool

`cleaner` is a lightweight console application that integrates seamlessly with popular editors and IDEs like Visual Studio, Visual Studio Code, etc.

`cleaner` complements the search functionality in these tools and is built to be fast and efficient when it comes to searching through files and folders, counting lines, listing lines that match specific patterns, and handling file and directory operations.

Searching effectively is powerful, but searching through everything—especially in large codebases—can be time-consuming and resource-intensive. cleaner is designed to handle these situations. It allows searching in parts, searching within sections of code, and presenting search results in a way that suits the intended purpose.

Why the name `cleaner`? Managing code often means cleaning—removing clutter, refactoring, or reorganizing. But first, you need to find what needs fixing. cleaner helps you search smarter, so you can clean better.

---

## Table of Contents
- [Install](#install)
- [Compare cleaner commands with bash utilities as dotted list](#compare-cleaner-commands-with-bash-utilities-as-dotted-list)
- [Usage](#usage)
- [Choose the right command](#choose-the-right-command)
- [Commands](#commands)
  - [config](#config)
  - [count](#count)
  - [find](#find)
  - [list](#list)
  - [copy](#copy)
  - [dir](#dir)
  - [paste](#paste)
  - [history](#history)
  - [run](#run)
  - [help](#help)
  - [version](#version)
- [Global options](#global-options)
- [Rule commands](#rule-commands)
- [Using cleaner with LLM agents](#using-cleaner-with-llm-agents)
- [Examples](#examples)
- [Scripting and Advanced Usage](#scripting-and-advanced-usage)
- [Supported File Extensions](#supported-file-extensions-and-languages)
- [Notes](#notes)

---

## Install

Easiest is to just copy cleaner executable to windows/system32 or /usr/local/bin if you are running windows or linux.  
Tip: Create a tool folder and set path for that where tools are placed.
Viruscheckers to check binaries (remember that they often report one or two false positives): 
- https://www.virustotal.com/ 

## Compare cleaner commands with bash utilities:

- `cleaner dir` / `cleaner ls`: Enhanced file listing with filters (like `ls`/`dir`)
- `cleaner copy` / `cleaner cp`: Copy files with content filters and previews (like `cp`)
- `cleaner count`: Analyze lines/code/comments/strings or patterns (like `wc`)
- `cleaner list`: Line-based pattern search with filters/segments (like `grep`)
- `cleaner find`: Text-based search (non-line-bound; multi-line patterns, code-focused; (like`grep`)
- `cleaner history`: Command reuse and tracking (like command history utilities)
- `cleaner config`: Manage tool settings like how to color output, or set characers to improve readability
- `cleaner` / `cleaner help`: Display usage info and command details

## Usage

```text
cleaner.exe <command> [options]
```

- **command**: Operation to perform, such as `list`, `find`, `count`, or `dir`.
- **options**: Command-specific or global options.
- **filter**: The first positional argument can be a file wildcard such as `*.h;*.cpp`.

## Choose the right command

| Goal | Command | Output |
|---|---|---|
| Find exact matching lines | `list` | `path:line - [text]` |
| Find a match spanning several lines | `find` | Match text and surrounding context |
| Count matches or lines by file | `count` | Per-file counts |
| Find which files match | `dir` | File names only |
| Copy selected files | `copy` | Copied files |
| Repeat previously used commands | `history` | Saved command entries |

A common agent workflow is:

1. Use `dir` to find candidate files.
2. Use `count` to determine where matches are concentrated.
3. Use `list` for single-line matches or `find` for multiline blocks.

### Recursive searches

Use `-R` to search subfolders. The shorthand `*` after a command applies recursion and selects all files:

```text
# Windows
cleaner list * pattern
cleaner count * assert;for;if;while
cleaner dir *

# Linux
cleaner list ** pattern
cleaner count ** assert;for;if;while
cleaner dir **
```

Use `--recursive <depth>` when a specific depth is required.

---

### Usage examples with all-file shortcuts
Cleaner supports shortcuts to make common searches easier to type.
On Windows, use `*`; on Linux, use `**` or `.` because `*` has different shell expansion behavior. The shortcut means that cleaner should scan all files in the current folder and subfolders. It is equivalent to `-R --source *`.

- `cleaner count *` (Windows) or `cleaner count **` (Linux): count lines in all files in the current folder and subfolders.
- `cleaner count * assert;for;if;while` (Windows) or `cleaner count ** assert;for;if;while` (Linux): count the patterns "assert", "for", "if", and "while".
- `cleaner list * assert` (Windows) or `cleaner list ** assert` (Linux): list rows matching the pattern "assert".
- `cleaner dir *` (Windows) or `cleaner dir **` (Linux): list all files in the current folder and subfolders.

## Commands

### config
Manages configuration settings for cleaner.  
`cleaner-configuration.json` file is used to store configuration settings for cleaner and is placed in the user's home directory under `~/.cleaner/` on Linux or `%USERPROFILE%\.cleaner\` on Windows.

**Options:**
- `--create`: Create a new configuration file in the user's home directory.
- `--edit`: Edit the existing configuration file if any file is associated with the extension `json`.
- `--local`: Create configuration file in current directory.
- `--backup`: Create a backup copy of the configuration file.

### count
Counts lines in files or folders, or counts pattern occurrences.

**Options:**
- `--filter <pattern>`: Filter files using wildcard patterns (e.g., `*.h;*.cpp`).
- `--pattern <patterns>`: Patterns to count, separated by `;`. Note that adding a pattern switches to counting pattern occurrences instead of lines.
- `--source <path;path>`: File or folder to count lines in. If not specified, the current directory is used. Cleaner supports positional arguments for source path, so you can use `cleaner count /home/username/dev/project/src/`. Multiple sources are separated by `;`.
- `--ignore <match;match;match>`: Ignore files or folders matching the specified patterns. Multiple patterns are separated by `;`.
- `--recursive <depth>`: Perform the operation recursively up to the specified depth.
- `--rpattern <regex>`: Use a regular expression pattern to search for more complex text matches within file content.
- `--ignore <match>`: Ignore files or folders matching patterns (multiple separated by `;`)
- `--segment <name>` : Segment in code to find patterns. Valid segment **name** are: code, **comment**, **string**, and **all** (all = all code).
- `--output <file>`: Save the output to a file.
- `--page <index>`: Print the output to the console from slected page, default page size is 10 lines.
- `--page-size <size>`: Specify the number of lines per page for console output.
- `--sort <column>`: Sort the output by column name when result is printed to console.
- `--stats <type>`: Show statistics for the specified pattern. Currently "sum" is the only statistic available.
- `--table <name>`: Specify a table name for SQL output.
- `--comment <chars>`: Pair of characters marking start and end for comments.
- `--string <chars>`: Pair of characters marking start and end for strings.
- `--where <condition>`: Specify conditions for filtering file names in result. Condition is a script expression that evaluates to true or false. If true the file is included in result.
- `-R`: Search recursively in current or selected folder as deep as possible (max 16 levels).
- `-llm`: Adapt the result format for use by an LLM.
- `--vs`: Adapt to Visual Studio output window format, making files clickable.
- `--win`: Windows-specific functionality, adapting to features specific to Windows.

---

### find
Find is similar to `list` command except that it isn't line based, it searches for patterns in all code for source files and that menas that it is possible to find patterns that spans multiple lines.
Using more advanced regex patterns is better suited for this command.
Also remember that code is stripped of comments and strings before searching. Finding patterns in comments or strings is not supported in this command. There you need to use `list` command instead. Reason for this is that `find` is targeted for finding patterns in code logic, and to simplify the search queries.

**Options:**
- `--filter <pattern>`: Filter files using wildcard patterns, multiple patterns are separated by `;`.
- `--pattern <patterns>`: Patterns to search for, separated by `;`.
- `--rpattern <regex>`: Regular expression pattern to search for. Use multiple `--rpattern` to find more than one pattern.
- `--kv <keys@format>` : Key or keys to read values for and format how keys are found in code. This is a shortcut for `--keys` and `--kv-format` options. If keys contains `@` this doesn not work. 
  Example: `--kv "key1,key2,key3@[]:"`
- `--keys <key1;key2,...>`: Keys to read values for. This is used to extract key-value pairs from the code to produce a report from the code. When multiple keys are specified in `keys` option they are separated by `;` and the value for each key is printed on a separate line in the output. 
- `--header <key>`: Select columns or keys to include in the output as header.
- `--footer <key>`: Select columns or keys to include in the output as footer.
- `--brief`: Enable brief output format for key-value pairs. Based on output format this varies but generally shows a condensed view to simplify understanding.
- `--kv-format <format>`: Format how keys are found in code. 2 or 3 characters are expected, like `{}:` for `{key: value}`, `[]:` for `[key: """value with space and new line characters"""]` for  or `()=`. The key value logic tries to figure out how to read it and flexibilitye is the key. If format is not specified, it defaults to separate key with space character and read value until end of line or double space characters.
- `--kv-where <condition>`: Specify conditions for filtering key-value pairs. This allows for more precise extraction based on specific criteria.
- `--source <path>`: File or folder to search for patterns. If not specified, the current directory is used. Cleaner support positional arguments for source path, so you can use `cleaner find /home/username/dev/project/src/`.
- `--ignore <match;match;match>`: Ignore files or folders matching the specified patterns. Multiple patterns are separated by `;`.
- `--segment <name>` : Segment in code to find patterns. Valid segment **name** are: code, **comment**, **string**, and **all** (all = all code).
- `--recursive <depth>`: Perform the operation recursively up to the specified depth.
- `--context <lines>`: Show surrounding lines of a match, where `<lines>` is the number of lines to show before and after the match or if only one number is specified it will show that many lines after the match.
- `--llm-output <format>`: Provide output adapted for large-language-model processing.
- `--max-output-size <size>`: Limit the amount of returned output.
- `--quiet`: Hide file positions in the output.
- `--clip`: Investigate the clipboard for a related file path or search value.
- `--files-only`: Print each matching file and the number of matches instead of the matching lines.
- `--rule <rule>`: Define rules for what actions to perform on found matches. This could include formatting, outputting, or further processing.
- `--script <file>`: Execute an external script file for advanced and custom processing of search results. Ideal for complex automation.
- `--max <count>`: Limit the number of results.
- `--width <size>`: Width for output formatting.
- `--match-all`: Require all specified patterns to match within the same line or row for a result to be considered valid.
- `--where <condition>`: Specify conditions for filtering file names in result. Condition is a script expression that evaluates to true or false. If true the match is included in result.
- `-R`: Search recursively in current or selected folder as deep as possible (max 16 levels).
- `-llm`: Adapt the result format for use by an LLM.
- `--vs`: Adapt to Visual Studio output window format, making files clickable.
- `--win`: Windows-specific functionality, adapting to features specific to Windows.

---

### list
Lists rows matching specified patterns in files or folders.

**Options:**
- `--filter <pattern>`: Filter files using wildcard patterns, multiple patterns are separated by `;`.
- `--pattern <patterns>`: Patterns to search for, separated by `;`.
- `--source <path>`: File or folder to search for patterns. If not specified, the current directory is used. Cleaner support positional arguments for source path, so you can use `cleaner list /home/username/dev/project/src/`.
- `--ignore <match;match;match>`: Ignore files or folders matching the specified patterns. Multiple patterns are separated by `;`.
- `--rpattern <regex>`: Regular expression pattern to search for.
- `--segment <name>` : Segment in code to find patterns. Valid segment **name** are: code, **comment**, **string**, and **all** (all = all code).
- `--recursive <depth>`: Perform the operation recursively up to the specified depth.
- `--context <lines>`: Show surrounding lines of a match, where `<lines>` is the number of lines to show before and after the match or if only one number is specified it will show that many lines after the match.
- `--max-output-size <size>`: Limit the amount of returned output.
- `--clip`: Investigate the clipboard for a related file path or search value.
- `--files-only`: Print each matching file and the number of matches instead of the matching lines.
- `--expression <expr>`: Provide an inline script expression for advanced customization of search results. This enables non-standard functionality and complex processing.
- `--script <pattern>`: Execute an external script file for advanced and custom processing of matched rows. Ideal for complex automation tasks.
- `--max <count>`: Limit the number of results.
- `--segment <type>`: Segment in code to find patterns. Valid segments are: code, **comment**, **string**, and **all** (all = all code).
- `--match-all`: Require all specified patterns to match within the same row for it to be included in the results.
- `--where <condition>`: Specify conditions for filtering file names in result. Condition is a script expression that evaluates to true or false. If true the match is included in result.
- `-R`: Search recursively in current or selected folder as deep as possible (max 16 levels).
- `-llm`: Adapt the result format for use by an LLM.
- `--vs`: Adapt to Visual Studio output window format, making files clickable.
- `--win`: Windows-specific functionality, adapting to features specific to Windows.

---

### copy
Copies files from source to destination.

**Options:**
- `--source <path>`: File to copy.
- `--target <path>`: Destination where file is copied to.
- `--newer <timestamp>`: Only copy files where the difference are newer/older than found file. Usefull if moving files between computers/cloud and dates are not in sync.
- `--filter <pattern>`: Filter files using wildcard patterns, multiple patterns are separated by `;`.
- `--pattern <patterns>`: Search for one or more patterns in file content before copying.
- `--rpattern <regex>`: Select files using a regular expression.
- `--ignore <match;match;match>`: Exclude matching folder names.
- `--segment <name>`: Limit content matching to `code`, `comment`, `string`, or `all`.
- `--where <condition>`: Filter selected files using a condition.
- `--where-expression <expression>`: Filter selected files using the internal expression format.
- `--backup`: If destination file exists, make a backup before copying.
- `--overwrite`: Overwrite existing destination files.
- `--preview`: Show the copy operation without applying it.
- `-R`: Copy recursively through subfolders.

---

### dir (alias: ls)
Lists files in a directory.
Dir differs from normal dir/ls in that it addapted to work for developers or people that work with code related files. For example it can filter files basedon whats inside the file.

**Options:**
- `--filter <pattern>`: Filter files using wildcard patterns, multiple patterns are separated by `;` (e.g., `*.h;*.cpp`).
- `--pattern <patterns>`: Patterns to search for, separated by `;`.
- `--source <path>`: Directory to list.
- `--ignore <match;match;match>`: Ignore files or folders matching the specified patterns. Multiple patterns are separated by `;`.
- `--rpattern <regex>`: Use a regular expression pattern to search for more complex text matches within file content.
- `--segment <name>` : Segment in code to find patterns. Valid segment **name** are: code, **comment**, **string**, and **all** (all = all code).
- `--script <file>`: Execute an external script file for advanced processing of the listed files. Useful for custom formatting or filtering.
- `--sort <column>`: Sort the output by column name when result is printed to console.
- `--where <condition>`: Specify conditions for filtering file names in result. Condition is a script expression that evaluates to true or false. If true the file is copied.
- `--where-expression <expression>`: Filter files using the internal expression format.
- `--max <count>`: Limit the number of listed files.
- `--parents`: Include parent folders in listed file names.
- `--directory`: Display directory information only.
- `--compact`: Display a compact format similar to `ls`.
- `-R`: Search recursively in current or selected folder as deep as possible (max 16 levels).
- `-llm`: Adapt the result format for use by an LLM.
- `--vs`: Format the output to be compatible with the Visual Studio Output window, enabling seamless integration with the IDE.
- `--win`: Enable Windows-specific functionality, adapting the listing behavior to leverage Windows operating system features.

---

### paste
Paste text from clipboard or read from input file.

**Options:**
- `--source <files>`: Files to read from instead of clipboard.

---

### history
Cleaner history management allows you to create "history" files and store commands that you want to execute often. This is useful for re-running commands without having to type them out again, or for keeping track of frequently used commands.  
History files are named to `.cleaner-history.xml` and cleaner will try to find local history, history file places in current or parent folders. If no local history file is found it will use the global history file placed in the user's home directory under `~/.cleaner/` on Linux or `%USERPROFILE%\.cleaner\` on Windows.  

- Alias for history are `hi`, typing `cleaner hi` is same as `cleaner history`. This speeds up usage of history command because its used often.

Create history file in home directory: `cleaner history -create -home`  
Create history file in local directory: `cleaner history -create -local`  
Print history: `cleaner history -print` or `cleaner history -print -home`.  

Adding entry to history is done using the global option `--add-to-history <alias>` when executing any command.  
Sample: `cleaner count "**" --add-to-history "count-rows"`.  
To execute a history entry use `cleaner history --run <entry>` where entry is the alias or index number of the history entry. Or as the `--run` is default so it can be written as `cleaner history <entry>`.

History can handle variables that can be used in commands. These variables are defined when a history entry is created and can be specified when the command is executed. This enables customization of commands based on the user's needs at each execution instance. Cleaner will then ask for the values of these variables before the command is executed. And the value of the variable is replaced in the command before it is executed.  

**Override** options in selected history entry is done by adding the options after the history entry when executing the command. History will then replace the options in the history entry with the new options specified. This allows for further customization of commands without modifying the original history entry.

**Options:**
- `--run <entry>`: Run history entry, this will run the command from history.
- `-create`: Initialize history logic, creates folders and files needed to manage history, also enables configuration settings.
- `-delete`: Delete history file (if exists). But of course you can just delete the file manually.
- `-print`: Print history, this will print all of the history entries.
- `-edit`: Edit history file if it exists.
- `-local`: Create history file in current directory.
- `-menu`: Show history menu for easier navigation and execution of history entries.
- `--remove <entry>`: Remove specific history entry.
- `--index <number>`: Specify a history entry by its index number when using `--run`, `--set-alias` or `--remove`.
- `--width <number>`: Specify the width of the output when printing history.
- `--set-alias <alias>`: Set a custom alias for a specific history entry for easier recall.

---

### run
Run command from loaded command templates.

**Options:**
- `--name <name>`: Name or index for command to execute.
- `--list`: List commands found in loaded settings.

---

### help
Displays help information for the application.  

**Options:**
- `-commands`: Print list of all available commands.


---

### version
Displays the version of the application.

---

## Global options
These options can be used with any command to modify its behavior globally. Behaviour might be different depending on the command used.

- `--add-to-history <alias>`: Add to history with alias name
- `--logging-severity <severity>`: Specify severity level for logging. Valid values are: `verbose`, `debug`, `info`, `warning`, `error`, `fatal`.
- `--config <file>`: Specify a configuration file to use. If not specified, the default configuration file is used if it exists.
- `--editor <type>`: Type of editor integration. `vs` (Visual Studio) or `vscode` (Visual Studio Code) are currently supported.
- `--history <file>`: File to store command history. If not set, history is not stored.
- `--mode <mode>`: Specifies the operational mode of the tool, adapting its behavior for different code analysis purposes. Available modes: `review`, `stats`, `search`, `changes`, `audit`, `document`.
- `--recursive <depth>`: Operation should be recursive, by setting number decide the depth.
- `--output <file>`: Save output to the specified file. Overwrites the file if it exists. Defaults to stdout if not set.
- `--prompt <values>`: Prompts for values that are typed before executing expression. These values will be asked for.
- `--detail <level>`: Set detail level on information presented to user. levels are basic, standard, extended, full or 0,1,2,3. If detail set as flag then standard is used.
- `--path-filter <directory>`: Filter settings to match directories where files are searched in, this is used to limit the search to specific directories. One or more patterns for directories can be set
**Flags**
- `-logging-csv`: Add csv logger, prints log information using the csv format.
- `-print`: Results from command should be printed to console.
- `-icase`: Ignore case when matching patterns.
- `-word`: Match whole words only when patterns are used.
- `-help`: Prints help information about command.
- `-verbose`: Write information about operations that might be useful for user.
---

## Rule commands

### Rule and how to use rules
Cleaner supports advanced scripting capabilities, allowing users to define custom rules and patterns for searching and manipulating code segments. This feature is particularly useful for complex searches or when integrating cleaner into larger workflows. Or format output to for different purposes.  
Sample is to show code between `@code` and `@endcode` markers:
```
cleaner find -R --source "path/to/source" --pattern "@TAG;#database" -match-all --rule "select-between:@code,@endcode"
```
This will extract sample code between `@code` and `@endcode` markers in the source files, that are tagged with `@TAG` and `#database`.  

Avalable rules are:
- `select-between:<start>,<end>`: Selects text between specified start and end markers.
- `select-line:<marker>`: Selects line at the specified line marker. If no marker is specified, it selects line where match was found.
- `select-all`: Selects all text in the segment.

---

## Using cleaner with LLM agents

Cleaner can adapt its output and help text for LLM agents (Copilot, Claude, etc.). Use it to retrieve exact files,
matching lines, or multiline code blocks instead of reading whole source trees. This keeps agent context small and
makes navigation to the source result more reliable.

Before using a command for the first time, print its compact help:

```text
cleaner help list -llm
cleaner help find -llm
cleaner help count -llm
cleaner help dir -llm
```

### The `-llm` flag
Add `-llm` (single dash) to `list`, `find`, `count` and `dir`:
- `list` and `find`: matches are printed as `path:line - [text]`; with `--context` the match lines are marked with `>` so they can be told apart from context lines.
- `dir`: compact output. First a `Current Directory:` line, then one path per line relative to that directory (full path = current directory + `\` + entry).
- `count`: table with counts per file.

### LLM help
Use `-llm` together with `help` to get a compact help text written for agents (no decoration, only the options an agent needs, stated output format and examples). Without `-llm` the normal user help is printed.
```
cleaner help list -llm
cleaner help find -llm
cleaner help count -llm
cleaner help dir -llm
```

### Recommended workflow for agents
1. `dir` to find which files exist (add `--pattern` to only list files containing text).
2. `count` to scope where something is used and how often.
3. `list` (single line) or `find` (multi-line) to get exact lines, with `--context` to read surrounding code.
4. Edit based on the exact lines found, do not read whole files.

### Rules of thumb
- Filter is the first positional argument, e.g. `"*.h;*.cpp"` (use `--filter` otherwise).
- Always set `--current-directory`, add `-R` for subfolders.
- Always bound output: `--max N` for `list`, `find` and `dir`; `--page-size N` for `count`.
- Separate several literal patterns with `;`, repeat `--rpattern` for several regular expressions (Boost.Regex, Perl syntax).
- `--context N` shows N lines after a match, `--context S,N` shows N lines from offset S (negative starts before the match, e.g. `--context -2,5`).
- `--segment code` (default) skips comments and strings; use `comment`, `string` or `all` to search them.
- Progress lines (`Find in files: ...`) are noise and exit code -1 is normal; judge success from the output.

### Sample instructions for an LLM
Put something like this in the agent instruction file (e.g. `copilot-instructions.md`):
```
## Searching the code with cleaner

Use `C:\Tools\cleaner.exe` for ALL code searching and file listing, instead of reading whole files,
guessing, or using PowerShell `dir` / `Get-ChildItem`.
Call it from PowerShell by full path: `& 'C:\Tools\cleaner.exe' <command> ...`

### Commands
- `list`: single-line matches (names, calls, declarations). `find` takes the same options but matches across lines
- `count`: matches per file. Use for scoping only, then use `list` or `find` for exact lines before editing
- `dir`: list files (not folders). With `--pattern` only files containing the text

### Get the options before the first use
Before using a command for the first time in a chat, run
`& 'C:\Tools\cleaner.exe' help <list|count|dir> -llm` (`list` also covers `find`) and follow its output.
Do not guess option names: unknown options print help and `ERROR: Unknown option`.

### Always
- Filter is the first positional argument, e.g. `"*.h;*.cpp"`. Use `--filter` if it is not first.
- Set `--current-directory "<folder>"`. Add `-R` to include subfolders.
- Bound output: `--max N` for `list`, `find` and `dir`; `--page-size N` for `count`.
- Use `-llm` (single dash) on every command. With `list` and `find`, also use `--context N` to read surrounding code.
- Separate several literal patterns with `;`. Repeat `--rpattern` for several regex expressions.

### Output
`list` and `find`: lines look like `path:line - [text]`. `dir`: a `Current Directory:` line, then paths relative to it.
Ignore progress lines ("Find in files: ..."). The exit code is often -1 even when the output is correct, so judge success from the output.
```

---

## Examples

### Count lines in files found in active folder
Go to folder and write (Windows): `cleaner.exe count` or Linux: `cleaner count`  
Sort by column name "filename" and print to console: `cleaner count -R --sort filename`
Sort on code lines and only count lines in cpp files: `cleaner count -R --sort code --filter *.cpp`

### List rows matching specified patterns in files or folders
`cleaner list /home/username/dev/project/src/ --pattern text-to-find --recursive 3`

### Count lines in a folder recursively
Using `-R` to search recursively and `--source` to specify the folder:  
`cleaner.exe count --source "C:\dev\project" --recursive 3 --filter ".cpp;.h" --output "result.txt"`

### List patterns in files
`cleaner.exe list --source "D:\tests" --recursive 2 --pattern "TEST_CASE,EXPECT,static_assert"`

### List files in Visual Studio ouput window (make sure that one instance of visual studio is open)
`cleaner list --source "project-full-path" -vs --pattern "TEST_CASE,EXPECT,static_assert"`

### Use the dir command to list *.cpp* files in current directory and subfolders (no source = current directory)
`cleaner dir -R "--filter", "*.cpp"`

### View last page for the largest files
`cleaner count -R "--page", "-1"`

### With "context" option, you can see the surrounding lines of a match
`cleaner list -R --filter "*.h" --pattern "#pragma once" --context 20` - This probably shows some includes statements after the match
`cleaner list -R --filter "*.h" --pattern "using pointer" --context "-10 20"` - Shows 10 lines before and 20 lines after an may inform about member types.

### Find patterns in code logic
`cleaner find -R --source "C:\dev\project" --rpattern "if\s*\([^\)]*\)\s*[^\s{][^\n;]*" --context 3 --max 10` - Finds `if` statements without `{}` conditions and shows 3 lines of context around each match.

### Find code between markers
`cleaner find -R --source "C:\dev\project\filename.cpp" --pattern "#database" --rule "select-between:@code,@endcode"`  
Finds code between `@code` and `@endcode` markers in the selected source file were pattern `#database` is found.

### Key value pairs samples
`cleaner find -R --source "C:\dev\project" --segment comment --pattern "@file" --keys "@file,@brief"` -Prints the doxygen @file and @brief values for files.

if you have **TODO** markers in your code you could format them like this: `// TODO: [description: "Add logging to <file>"]`
`cleaner find -R --source "C:\dev\project" --segment comment --pattern "TODO:" --keys "description" --kv-format "[]:"` - This will find all TODO markers in comments and print the description value for each TODO marker.
*Same command as above*
`cleaner find -R --source "C:\dev\project" --pattern "c--TODO:" --kv "description@[]:"`

*Produce output with header and where key value pairs are placed in columns, sample output under*   
`cleaner find -R --source "C:\dev\project" --kv-format", "[]:" --pattern "@TASK" --kv "name;date;description;sample" --header "name"`  
```
+- config ----------------------------------------------------------------------+
C:\dev\home\DOD\target\TOOLS\FileCleaner\cli\CLIConfig.h(69)
description: ## Open configuration file if it exists.
             For windows this file should be placed in `C:\Users\<username>\AppData\Local\cleaner\cleaner-configuration.json`.
             For linux this file should be placed in `~/.local/share/cleaner/cleaner-configuration.json`.
```

### Join multiple files
`cleaner join --source "file1.txt;file2.txt;file3.txt" --destination "combined.txt" --backup`

### Use history functionality
`cleaner history --create` - Initialize history tracking
`cleaner history --list` - Show all previous commands
`cleaner history --run 5` - Run the 5th command from history

### Run predefined commands
`cleaner run --list` - Show available command templates
`cleaner run --name "search-todos"` - Execute a predefined command template

---

## Scripting and Advanced Usage

### Scripting Functions Reference

Cleaner provides a powerful set of built-in functions that can be used in scripting expressions, particularly with the `--where`, `--kv-where`, and `--expression` options. These functions are organized into categories and support mathematical operations, string manipulation, and logical evaluations.

#### Basic Syntax
Functions are called using the format: `function_name(arg1, arg2, ...)`  

Namespaces are used to group functions, for example all string functions are within the namespace `str::`, so to call the `length` function you would write: `str::length(text)`.  
Namespaces makes it easier to find functions and avoid name collisions and supporting a lot more functionality without cluttering the global namespace.


#### Mathematical Functions in global namespace

| Function | Syntax | Description | Example |
|----------|--------|-------------|---------|
| `abs` | `abs(number)` | Returns the absolute value of a number | `abs(-5)` → `5` |
| `all_true` | `all_true(a, b, ...)` | Returns true if all values are true | `all_true(1, 2, 3)` → `true` |
| `any_true` | `any_true(a, b, ...)` | Returns true if any value is true | `any_true(0, 1, 0)` → `true` |
| `average` | `average(a, b, ...)` | Calculates the mean of values | `average(10, 20, 30)` → `20` |
| `ceil` | `ceil(number)` | Rounds a number up to the nearest integer | `ceil(3.2)` → `4` |
| `floor` | `floor(number)` | Rounds a number down to the nearest integer | `floor(3.8)` → `3` |
| `if` | `if(condition, true_value, false_value)` | Conditional expression | `if(5 > 3, "yes", "no")` → `"yes"` |
| `is_not_null` | `is_not_null(value)` | Returns true if value is not null | `is_not_null(0)` → `true` |
| `is_null` | `is_null(value)` | Returns true if value is null | `is_null(null)` → `true` |
| `max` | `max(a, b, ...)` | Returns the maximum value | `max(5, 10, 2)` → `10` |
| `median` | `median(a, b, ...)` | Returns the middle value | `median(1, 3, 5)` → `3` |
| `min` | `min(a, b, ...)` | Returns the minimum value | `min(5, 10, 2)` → `2` |
| `product` | `product(a, b, ...)` | Multiplies all numbers together | `product(2, 3, 4)` → `24` |
| `round` | `round(number)` | Rounds a number to the nearest integer | `round(3.5)` → `4` |
| `stddev` | `stddev(a, b, ...)` | Calculates standard deviation | `stddev(2, 4, 4, 4, 5, 5, 7, 9)` → `2` |
| `sum` | `sum(a, b, ...)` | Adds all numbers together | `sum(3, 7, 5)` → `15` |
| `variance` | `variance(a, b, ...)` | Calculates variance | `variance(2, 4, 4, 4, 5, 5, 7, 9)` → `4` |

#### Logical Functions in global namespace

| Function | Syntax | Description | Example |
|----------|--------|-------------|---------|
| `if` | `if(condition, true_value, false_value)` | Conditional evaluation | `if(size > 1000, "large", "small")` |
| `is_null` | `is_null(value)` | Checks if a value is null | `is_null(description)` |
| `is_not_null` | `is_not_null(value)` | Checks if a value is not null | `is_not_null(filename)` |

#### String Functions

All string functions is within the namespace `str::`.

| Function | Syntax | Description | Example |
|----------|--------|-------------|---------|
| `char_at` | `char_at(text, index)` | Gets character at specified position (0-based) | `char_at("hello", 1)` → `"e"` |
| `count` | `count(haystack, needle)` | Counts occurrences of substring | `count("hello", "l")` → `2` |
| `ends_with` | `ends_with(haystack, suffix)` | Checks if string ends with suffix | `ends_with(filename, ".cpp")` |
| `find` | `find(text, word, offset)` | Finds substring position (returns -1 if not found) | `find("hello", "ll", 0)` → `2` |
| `has` | `has(haystack, needle)` | Checks if string contains substring | `has(content, "TODO")` |
| `has_tag` | `has_tag(text, tag)` | Checks if text contains specific tag | `has_tag(comment, "@CODE")` |
| `is_alpha` | `is_alpha(text)` | Checks if string contains only alphabetic characters | `is_alpha("Hello")` → `true` |
| `is_empty` | `is_empty(text)` | Checks if string is empty or whitespace-only | `is_empty("  ")` → `true` |
| `left` | `left(text, count)` | Gets leftmost characters | `left("hello", 2)` → `"he"` |
| `length` | `length(text)` | Gets string length | `length("hello")` → `5` |
| `list_tags` | `list_tags(text)` | Extracts unique tags as CSV | `list_tags("@code @test @code")` → `"code,test"` |
| `ltrim` | `ltrim(text)` | Removes leading whitespace | `ltrim("  hello")` → `"hello"` |
| `mid` | `mid(text, start, length)` | Extracts substring | `mid("hello", 2, 3)` → `"ell"` |
| `missing` | `missing(haystack, needle)` | Checks if string lacks substring | `missing(content, "FIXME")` |
| `repeat` | `repeat(text, count)` | Repeats string N times | `repeat("ab", 3)` → `"ababab"` |
| `replace` | `replace(text, old, new)` | Replaces all occurrences | `replace("aabb", "a", "c")` → `"ccbb"` |
| `reverse` | `reverse(text)` | Reverses character order | `reverse("hello")` → `"olleh"` |
| `right` | `right(text, count)` | Gets rightmost characters | `right("hello", 2)` → `"lo"` |
| `rtrim` | `rtrim(text)` | Removes trailing whitespace | `rtrim("hello  ")` → `"hello"` |
| `starts_with` | `starts_with(haystack, prefix)` | Checks if string starts with prefix | `starts_with(path, "C:\")` |
| `substring` | `substring(text, start, length)` | Extracts substring (0-based start) | `substring("hello", 1, 3)` → `"ell"` |
| `tolower` | `tolower(text)` | Converts to lowercase | `tolower("Hello")` → `"hello"` |
| `toupper` | `toupper(text)` | Converts to uppercase | `toupper("hello")` → `"HELLO"` |
| `trim` | `trim(text)` | Removes leading/trailing whitespace | `trim("  hello  ")` → `"hello"` |

### Usage Examples with Scripting Functions

#### Filtering files by size and path length:
```bash
cleaner dir "*" --where "(size > 5000) and (str::length(path) > 75)"
```

#### Finding tags containing specific text:
```bash
cleaner find "*" --segment comment --pattern "@CODE" --keys "tag" --kv-where "str::find(tag, 'where', 0) != -1"
```

#### Complex conditional filtering:
```bash
cleaner dir "*" --where "if(size > 1000, 'large', 'small') = 'large' and str::ends_with(filename, '.cpp')"
```

#### String manipulation in conditions:
```bash
cleaner find "*" --pattern "@TASK" --kv-where "str::length(description) > 50 and str::has_tag(comment, 'urgent')"
```

#### Mathematical operations:
```bash
cleaner dir "*" --where "(size + 100) > 5000 and is_not_null(modified_date)"
```

### Rule System

Cleaner supports advanced scripting capabilities through rules, allowing users to define custom patterns for searching and manipulating code segments.

Available rules:
- `select-between:<start>,<end>`: Selects text between specified start and end markers
- `select-line:<marker>`: Selects line at the specified line marker (selects match line if no marker specified)
- `select-all`: Selects all text in the segment

Example extracting code between markers:
```bash
cleaner find -R --source "path/to/source" --pattern "@TAG;#database" --match-all --rule "select-between:@code,@endcode"
```

This will extract sample code between `@code` and `@endcode` markers in source files that are tagged with both `@TAG` and `#database`.

---

## Supported File Extensions and Languages

| Extension | Language | Comment Styles | String Formats |
|-----------|----------|---------------|---------------|
| `.cpp`, `.c`, `.h`, `.hpp`, `.cc`, `.cxx`, `.hxx`, `.ipp`  | C/C++ | Line: `//`<br>Block: `/* */` | Standard strings with escape chars<br>Raw strings: `R"()"` |
| `.cs` | C# | Line: `//`<br>Block: `/* */` | Standard strings with escape chars<br>Verbatim strings: `"""..."""` |
| `.fs` | F# | Line: `//`<br>Block: `/* */` | Standard strings with escape chars<br>Verbatim strings: `"""..."""` |
| `.kt` | Kotlin | Line: `//`<br>Block: `/* */` | Standard strings with escape chars<br>Multiline strings: `"""..."""` |
| `.swift` | Swift | Line: `//`<br>Block: `/* */` | Standard strings with escape chars<br>Multiline strings: `"""..."""` |
| `.java` | Java | Line: `//`<br>Block: `/* */` | Standard strings with escape chars |
| `.js` | JavaScript | Line: `//`<br>Block: `/* */` | Double and single quotes with escape chars<br>Template literals: `` ` ` `` |
| `.ts` | TypeScript | Line: `//`<br>Block: `/* */` | Double and single quotes with escape chars<br>Template literals: `` ` ` `` |
| `.jsx` | React JSX | Line: `//`<br>Block: `/* */` and `{/* */}` | Double and single quotes with escape chars<br>Template literals: `` ` ` `` |
| `.tsx` | React TSX | Line: `//`<br>Block: `/* */` and `{/* */}` | Double and single quotes with escape chars<br>Template literals: `` ` ` `` |
| `.go` | Go | Line: `//`<br>Block: `/* */` | Double quotes with escape chars<br>Raw string literals: `` ` ` `` |
| `.rs` | Rust | Line: `//`<br>Block: `/* */` | Standard strings with escape chars |
| `.html`, `.xml` | HTML/XML | Block: `<!-- -->` | Double quoted attributes |
| `.css` | CSS | Block: `/* */` | Double quoted values |
| `.py` | Python | Line: `#` | Double quoted strings |
| `.sql` | SQL | Line: `--`<br>Block: `/* */` | Double quoted strings |
| `.php` | PHP | Line: `//` and `#`<br>Block: `/* */` | Double and single quotes with escape chars |
| `.lua` | Lua | Line: `--`<br>Block: `--[[` `]]` | Double and single quotes with escape chars<br>Raw strings: `[[` `]]` |
| `.rb` | Ruby | Line: `#`<br>Block: `=begin` `=end` | Double and single quotes with escape chars |
| `.json` | JSON | None | Double quoted strings |
| `.pl`, `.pm` | Perl | Line: `#` | Double and single quotes with escape chars |
| `.sh`, `.bash` | Shell/Bash | Line: `#` | Double quotes with escape chars<br>Single quotes without escape chars |
| `.yaml`, `.yml` | YAML | Line: `#` | Double and single quoted strings |
| `.toml` | TOML | Line: `#` | Double and single quoted strings |
| `.dart` | Dart | Line: `//`<br>Block: `/* */` | Double quotes with escape chars<br>Raw strings: `r"..."` |
| `.clj` | Clojure | Line: `;` | Double quotes with escape chars |
| `.vim` | Vim Script | Line: `"` | Double quotes with escape chars<br>Single quotes with escape chars |
| `.txt`, `.md` | Plain text/Markdown | None | None defined |
| `.bat`, `.cmd` | Batch/Command | Line: `REM`<br>Line: `::` | Double and single quotes with escape chars |
| `.ps1` | PowerShell | Line: `#`<br>Block: `<#` `#>` | Double and single quotes with escape chars<br>Here-strings: `@"` `"@` |
| `.mak`, `.makefile`, `.ninja` | Make/Ninja | Line: `#` | None defined |
| `.ini` | INI/Config | Line: `;`<br>Line: `#` | None defined |

---

## Notes
- The application supports recursive operations with a configurable depth, or using `-R` for maximum depth (16 levels).
- Outputs can be saved to files or printed to the console.
- Wildcard patterns are supported for filtering files.
- SQL-related commands require a valid table name and database configuration.
- Visual Studio integration is available with the `--vs` option for clickable file paths.
- Command history can be enabled and configured for persistent command tracking.
- The tool supports various operational modes for different code analysis purposes.
- Advanced scripting capabilities allow for custom rules and complex automation tasks.

