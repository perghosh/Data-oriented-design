// @FILE [tag: cli, command, help] [description:implementation for CLI help operations] [type: source]

#include <cassert>

#include "CLIHelp.h"

NAMESPACE_CLI_BEGIN

namespace
{
   // ## LLM help
   // Compact, no decoration. Only options an agent needs are listed. Output format is stated so it can be parsed.

   constexpr std::string_view stringHelpListLLM_g = R"help(list: line-by-line search. Prints matching lines as `path:line - [text]`.
Use for single-line matches (names, calls, declarations). Use `find` for patterns spanning lines.

Usage:
  cleaner list "<filter>" -R --pattern "<text>" --current-directory "<folder>" --max 50 -llm

Required:
  "<filter>"             First positional argument. File wildcards separated by ';', e.g. "*.h;*.cpp"
  --current-directory    Folder to search in
  --pattern "<text>"     Literal text. Several values separated by ';'
  --rpattern "<regex>"   Boost.Regex (Perl syntax; supports lookarounds/backreferences, keep specific to avoid backtracking). Repeat the option for several.


Options:
  -R                     Search subfolders. Without it only the top folder is searched
  --recursive N          Limit recursive depth (default 16)
  --max N                Max matches returned. Always set it, e.g. 50
  --max-output-size N    Max output character count 
  --context N            Also show N lines after each match
  --context S,N          Show N lines starting at offset S from the match. Negative S starts before it: --context -2,5
  --segment <type>       code (default, skips comments and strings) | comment | string | all
  --ignore "a;b"         Skip folders with these names
  --icase                Ignore case
  --word                 Whole words only
  --match-all            Line must match ALL patterns (default: any pattern)
  -llm                   Output adapted for LLM, match lines marked with '>'. Use together with --context
  -files-only            File and number of matches only

Notes:
  Progress lines ("Find in files: ...") are noise. Exit code -1 is normal, judge by the output.
  Start with a small --max, then narrow the pattern or filter instead of raising --max.

Examples:
  cleaner list "*.h;*.cpp" -R --pattern CRouter --max 30 -llm --current-directory "C:\dev\project"
  cleaner list "*.cpp" -R --rpattern "^\s*void\s+\w+::Start" --context 0,6 -llm --current-directory "C:\dev\project"
  cleaner list "*.h" -R --pattern "Start;Stop" --match-all --word --max 20 --current-directory "C:\dev\project"
  cleaner list "*.cpp" -R --pattern "TODO" --segment comment --max 20 --current-directory "C:\dev\project"
)help";

   constexpr std::string_view stringHelpFindLLM_g = R"help(find: searches the whole content of each file, so a match can span several lines.
Use for multi-line patterns (function bodies, blocks, declarations split over lines). Use `list` for single lines.

Usage:
  cleaner find "<filter>" -R --rpattern "<regex>" --current-directory "<folder>" --max 20 -llm

Required:
  "<filter>"             First positional argument. File wildcards separated by ';', e.g. "*.h;*.cpp"
  --current-directory    Folder to search in
  --pattern "<text>"     Literal text. Several values separated by ';'
  --rpattern "<regex>"   Boost.Regex (Perl syntax; supports lookarounds/backreferences, keep specific to avoid backtracking). Repeat the option for several.

Options:
  -R                     Search subfolders. Without it only the top folder is searched
  --recursive N          Limit recursive depth (default 16)
  --max N                Max matches returned. Always set it, e.g. 20
  --max-output-size N    Max output character count 
  --context N            Also show N lines around each match
  --segment <type>       code (default, skips comments and strings) | comment | string
  --ignore "a;b"         Skip folders with these names
  --match-all            Result must match ALL patterns (default: any pattern)
  -llm                   Output adapted for LLM. Use together with --context
  -files-only            File and number of matches only

Notes:
  Matches can be large. Keep patterns specific and always set --max.
  Progress lines ("Find in files: ...") are noise. Exit code -1 is normal, judge by the output.

Examples:
  cleaner find "*.cpp" -R --rpattern "if\(.*\)\s*\{[^}]*return" --max 10 -llm --current-directory "C:\dev\project"
  cleaner find "*.h" -R --pattern "class CRouter" --context 10 -llm --current-directory "C:\dev\project"
)help";

   constexpr std::string_view stringHelpCountLLM_g = R"help(count: counts matches per file. Use for scoping only (where is something used, how often). Output is a table with counts per file.
Then use `list` or `find` to get the exact lines before reading or editing code.

Usage:
  cleaner count "<filter>" -R --pattern "<text>" --current-directory "<folder>"

Required:
  "<filter>"             First positional argument. File wildcards separated by ';', e.g. "*.h;*.cpp"
  --current-directory    Folder to search in
  --pattern "<text>"     Literal text. Several values separated by ';'
  --rpattern "<regex>"   Boost.Regex (Perl syntax; supports lookarounds/backreferences, keep specific to avoid backtracking). Repeat the option for several.

Options:
  -R                     Search subfolders. Without it only the top folder is searched
  --segment <type>       code (default, skips comments and strings) | comment | string | all
  --ignore "a;b"         Skip folders with these names
  --sort <column>        Sort result on this column
  --page-size N          Max rows per page (default 10)
  --page N               Page to print, for reading further results
  -llm                   Output adapted for LLM

Examples:
  cleaner count "*.h;*.cpp" -R --pattern CRouter --current-directory "C:\dev\project"
  cleaner count "*.cpp" -R --pattern "set;compare" --page-size 20 --current-directory "C:\dev\project"
)help";



   // ## User help
   // Fuller descriptions for a person at a terminal. Only the commonly used options are listed.

   constexpr std::string_view stringHelpListUser_g = R"help(list - Search files and list lines matching patterns. Searches line by line.

Usage: cleaner list [filter] [options]

Arguments:
  filter              File name wildcards, separated by ';' (for example "*.h;*.cpp"). All files if omitted
  --pattern           Text to search for. Separate several with ',' or ';'
  --rpattern          Regular expression to search for
  --source            File(s) or folder(s) to search in, separated by ';'
  --ignore            Folder names to exclude, separated by ';'
  --context N[,N]     Show context lines around each match (one or two numbers)
  --max N             Max number of matching lines returned
  --segment           Segment of code to search: code, comment, string or all
  --expression        Inline script expression for custom result handling
  --script            External script file for custom result handling

Flags:
  -R                  Search all subfolders (depth 16)
  --recursive N       Limit recursive depth (default 16)
  --match-all         All patterns must match in the same line
  --icase             Ignore case
  --word              Match whole words only
  --files-only        Print each file and its number of matches
  -llm                Output adapted for LLM
  --vs                Visual Studio output window format (clickable files)

Global:
  --current-directory Folder to run in
)help";

    constexpr std::string_view stringHelpFindUser_g = R"help(find - Search patterns in files. All file content is searched, so patterns can span lines.

Usage: cleaner find [filter] [options]

Arguments:
  filter              File name wildcards, separated by ';' (for example "*.h;*.cpp"). All text files if omitted
  --pattern           Text to search for, separated by ';'
  --rpattern          Regular expression to search for
  --source            Directory(ies) to start in, separated by ';'
  --ignore            Folder names to exclude, separated by ';'
  --context N         Show surrounding text for each result
  --max N             Max number of results
  --segment           Segment of code to search: code, string or comment
  --kv, --keys        Extract key-value pairs
  --header, --footer  Columns or keys to include as header or footer
  --rule              Rules for actions to perform on found matches
  --script            External script file for custom result handling
  --width N           Width of output

Flags:
  -R                  Search all subfolders (depth 16)
  --match-all         All patterns must match
  --quiet             Hide file positions in output
  --files-only        Print each file and its number of matches
  -llm                Output adapted for LLM
  --vs                Visual Studio output window format (clickable files)

Global:
  --current-directory Folder to run in
)help";

    constexpr std::string_view stringHelpCountUser_g = R"help(count - Count patterns, lines and segments in selected files.

Usage: cleaner count [filter] [options]

Arguments:
  filter              File name wildcards, separated by ';'. All found text files if omitted
  --pattern           Text to search for, separated by ',' or ';'
  --rpattern          Regular expression to search for
  --source            File(s) or folder(s) to count in
  --ignore            Folder(s) to ignore
  --segment           Segment of code to search in
  --sort              Sort result on column name
  --page N            Page to print
  --page-size N       Max rows per page (default 10)
  --where             SQL-like condition for filtering result
  --where-expression  Internal expression format for filtering result
  --stats             Add statistics to output
  --table             Table name, used when generating for example sql insert queries

Flags:
  -R                  Search all subfolders (depth 16)
  -llm                Output adapted for LLM
  --vs                Visual Studio output window format (clickable files)

Global:
  --current-directory Folder to run in
)help";

   constexpr std::string_view stringHelpDirUser_g = R"help(dir - List selected files, with many options for filtering what to list.

Usage: cleaner dir [filter] [options]

Arguments:
  filter              File name wildcards, separated by ';' (for example "*.txt;database.*"). All files if omitted
  --pattern           Only list files containing this text, separated by ';'
  --rpattern          Only list files matching this regular expression
  --source            Directory(ies) to start in, separated by ';'
  --ignore            Folder names to exclude, separated by ';'
  --segment           Segment of code to search when using patterns: code, string or comment
  --sort              Sort on column name (for example name, size, date)
  --where             Condition for filtering file names in result
  --where-expression  Internal expression format for filtering result
  --script            External script file for custom processing of the listed files
  --parents           Add parent folders to file names

Flags:
  -R                  List all subfolders (depth 16)
  --directory         Display directory information only
  --compact           Compact format, similar to ls on linux
  --detail <level>    basic, standard, extended, full (or 0-3), more columns per file
  -llm                Output adapted for LLM
  --vs                Visual Studio output window format (clickable files)

Global:
  --current-directory Folder to run in
)help";



   constexpr std::string_view stringHelpDirLLM_g = R"help(dir: list FILES (folders are not listed). Use it to find out which files exist.
With --pattern or --rpattern only files whose content matches are listed (file names only, no lines).
To see the matching LINES use `list`, `find` or `count`.

Usage:
  cleaner dir "<filter>" -R --current-directory "<folder>" --max 200 -llm

Required:
  --current-directory    Folder to list

Options:
  "<filter>"             First positional argument. File wildcards separated by ';', e.g. "*.h;*.cpp". All files if omitted
  --pattern "<text>"     Only list files containing this text, separated by ';'
  --rpattern "<regex>"   Boost.Regex (Perl syntax; supports lookarounds/backreferences, keep specific to avoid backtracking). Repeat the option for several.
  -R                     Include subfolders. The subfolder is part of the entry, e.g. sub\file.cpp
  --ignore "a;b"         Skip folders with these names
  --sort <column>        name | size | date
  --max N                Max entries returned
  -llm                   Compact output, see Output

Output (-llm):
  Current Directory: <absolute folder>
  <entry>                One per line, a path relative to the Current Directory, e.g. sub\file.cpp
  Full path = Current Directory + \ + entry, e.g. C:\project + sub\file.cpp = C:\project\sub\file.cpp

Notes:
  Without -R only the top folder is listed. To see how the project is organized, use -R with a filter.
  Avoid -R without a filter in large trees. Prefer this over PowerShell dir or Get-ChildItem.
  Progress lines are noise. Exit code -1 is normal, judge by the output.

Examples:
  cleaner dir -llm --current-directory "C:\dev\project"
  cleaner dir "*.h;*.cpp" -R --ignore "bin;obj;.vs" --max 100 -llm --current-directory "C:\dev\project"
  cleaner dir "CLI*.cpp" -R --sort date -llm --current-directory "C:\dev\project"
  cleaner dir "*.cpp;*.h" -R --pattern optionsApplication -llm --current-directory "C:\dev\project"
)help";



}

std::pair<bool, std::string> Help_g(CDocument* pdocument, const gd::cli::options* poptionsHelp, gd::cli::options* poptionsApplication)
{                                                                                                   assert(poptionsHelp != nullptr);
   if(poptionsHelp->exists("command") == true)
   {
      std::string stringDocumentation;
      auto  [bOk, stringError] = HelpCommand_g((*poptionsHelp)["command"].as_string(), poptionsHelp->exists("llm"), stringDocumentation);
      if( bOk == false ) return { false, stringError };

      pdocument->MESSAGE_Display(stringDocumentation);
   }

   return { true, "" };
}


std::pair<bool, std::string> HelpCommand_g( std::string_view stringCommand, bool bLLM, std::string& stringDocumentation)
{
   if( stringCommand == "list" )
   {
      stringDocumentation = bLLM ? std::string(stringHelpListLLM_g) : std::string(stringHelpListUser_g);
   }
   else if(stringCommand == "find")
   {
      stringDocumentation = bLLM ? std::string(stringHelpFindLLM_g) : std::string(stringHelpFindUser_g);
   }
   else if(stringCommand == "count")
   {
      stringDocumentation = bLLM ? std::string(stringHelpCountLLM_g) : std::string(stringHelpCountUser_g);
   }
   else if (stringCommand == "dir")
   {
      stringDocumentation = bLLM ? std::string(stringHelpDirLLM_g) : std::string(stringHelpDirUser_g);
   }
   else
   {
      return { false, "Unknown command for help: " + std::string(stringCommand) };
   }

   return { true, stringDocumentation };
}

NAMESPACE_CLI_END
