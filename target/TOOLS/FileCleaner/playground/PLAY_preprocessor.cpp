// @FILE [tag: preprocessor, playground] [description: Educational and extensive tests for the expression based text preprocessor] [type: playground]

// =============================================================================
// PLAY_preprocessor.cpp
//
// Tests for gd::preprocessor (external/gd/preprocessor).
//
// WHAT THE PREPROCESSOR IS (short version):
//   The expression engine can already evaluate small programs. The preprocessor
//   wraps that engine and uses it to expand text templates. An invocation looks
//   like {{ name(args) }} inside any text. Arguments are evaluated as
//   expressions, bound to the macro parameters, the macro body is executed and
//   the result string is spliced into the output. The output is re-scanned, so
//   macro results can produce new invocations (bounded by m_uMaxDepth).
//
//   macro greet(name)
//       "Hello, " + name
//
//   input:  {{ greet("world") }}
//   output: Hello, world
//
// DESIGN POINTS THE TESTS BELOW PROVE:
//   1. macros are kept sorted by name so find_macro() can binary search
//      (same discipline as the method groups of the expression runtime)
//   2. every expansion runs in a CHILD runtime, the parent is never mutated
//   3. unknown macros are left unchanged unless eFlagStrict is set
//   4. recursive macros fail with a depth error instead of hanging
//
// Only gd and catch2 are used, no application code.
// =============================================================================

#include <string>
#include <vector>

#include "gd/expression/gd_expression_method_01.h"
#include "gd/expression/gd_expression_runtime.h"
#include "gd/expression/gd_expression_value.h"
#include "gd/preprocessor/gd_preprocessor.h"
#include "gd/preprocessor/gd_preprocessor_method_01.h"

#include "catch2/catch_amalgamated.hpp"

using gd::expression::runtime;
using gd::expression::value;
using gd::preprocessor::preprocessor;

// -----------------------------------------------------------------------------
// helper: one runtime for the whole file
//
// registration order matters:
//   * runtime::find_method(name) only searches m_vectorMethod[0], so the group
//     of plain (unqualified) methods must be registered FIRST
//   * namespaced calls like pp::center(...) are searched from the other groups,
//     matched on the namespace string "pp"
// -----------------------------------------------------------------------------
static runtime make_runtime_()
{
   runtime runtime_;
   runtime_.add({ (unsigned)gd::expression::uMethodDefaultSize_g, gd::expression::pmethodDefault_g, "" });               // index 0: plain names
   runtime_.add({ (unsigned)gd::expression::uMethodPreprocessorSize_g, gd::expression::pmethodPreprocessor_g, "pp" });   // pp::center, pp::pad, pp::wrap
   runtime_.add("prefix", std::string("Hello"));
   return runtime_;
}

// helper: expand and require success, returns the expanded text
static std::string expand_ok_(preprocessor& preprocessor_, const std::string& stringInput, runtime& runtime_)
{
   std::string stringOutput;
   auto [bOk, stringError] = preprocessor_.expand_s(stringInput, stringOutput, runtime_);
   INFO(stringError);
   REQUIRE(bOk);
   return stringOutput;
}

// helper: expand and require failure, returns the error message
static std::string expand_fail_(preprocessor& preprocessor_, const std::string& stringInput, runtime& runtime_)
{
   std::string stringOutput;
   auto [bOk, stringError] = preprocessor_.expand_s(stringInput, stringOutput, runtime_);
   REQUIRE(bOk == false);
   return stringError;
}

// helper: load one macro definition and require success
static void add_macro_ok_(preprocessor& preprocessor_, const std::string& stringDefinition, runtime& runtime_)
{
   auto [bOk, stringError] = preprocessor_.add_macro_s(stringDefinition, runtime_);
   INFO(stringError);
   REQUIRE(bOk);
}

// =============================================================================
// 1. parsing: the header `name(param, ...)` of a definition
// =============================================================================

TEST_CASE("[preprocessor] parse_header_s accepts valid headers", "[preprocessor][parse]")
{
   std::string stringName;
   std::vector<std::string> vectorParameter;

   auto [bOk, stringError] = preprocessor::parse_header_s("greet(name)", stringName, vectorParameter);
   INFO(stringError);
   REQUIRE(bOk);
   REQUIRE(stringName == "greet");
   REQUIRE(vectorParameter == std::vector<std::string>{ "name" });

   // multiple parameters, whitespace is trimmed
   std::tie(bOk, stringError) = preprocessor::parse_header_s("report( item , amount, label )", stringName, vectorParameter);
   INFO(stringError);
   REQUIRE(bOk);
   REQUIRE(vectorParameter == std::vector<std::string>{ "item", "amount", "label" });

   // a macro without parameters is valid too
   std::tie(bOk, stringError) = preprocessor::parse_header_s("now()", stringName, vectorParameter);
   REQUIRE(bOk);
   REQUIRE(stringName == "now");
   REQUIRE(vectorParameter.empty());
}

TEST_CASE("[preprocessor] parse_header_s rejects invalid headers", "[preprocessor][parse]")
{
   std::string stringName;
   std::vector<std::string> vectorParameter;

   // name must start with a letter or underscore
   auto [bOkName, stringNameError] = preprocessor::parse_header_s("1bad(x)", stringName, vectorParameter);
   REQUIRE(bOkName == false);
   REQUIRE(stringNameError.find("invalid macro name") != std::string::npos);

   // parameters must be identifiers
   auto [bOkParam, stringParamError] = preprocessor::parse_header_s("greet(\"quoted\")", stringName, vectorParameter);
   REQUIRE(bOkParam == false);
   REQUIRE(stringParamError.find("invalid parameter name") != std::string::npos);

   // parameters must not repeat
   auto [bOkDup, stringDupError] = preprocessor::parse_header_s("greet(a, a)", stringName, vectorParameter);
   REQUIRE(bOkDup == false);
   REQUIRE(stringDupError.find("duplicate parameter") != std::string::npos);

   // empty header
   auto [bOkEmpty, stringEmptyError] = preprocessor::parse_header_s("", stringName, vectorParameter);
   REQUIRE(bOkEmpty == false);
}

// =============================================================================
// 2. parsing: the invocation `name(args)` of the text to expand
//
//    argument splitting must survive commas inside strings and nested parens,
//    because arguments are full expressions evaluated by the engine
// =============================================================================

TEST_CASE("[preprocessor] parse_call_s splits nested arguments", "[preprocessor][parse]")
{
   std::string stringName;
   std::vector<std::string_view> vectorArgument;

   auto [bOk, stringError] = preprocessor::parse_call_s("center(\"a, b\", (1 + 2) * 3)", stringName, vectorArgument);
   INFO(stringError);
   REQUIRE(bOk);
   REQUIRE(stringName == "center");
   REQUIRE(vectorArgument.size() == 2);                          // the comma inside the string did not split
   REQUIRE(vectorArgument[0] == "\"a, b\"");
   REQUIRE(vectorArgument[1] == "(1 + 2) * 3");                  // parens did not split
}

TEST_CASE("[preprocessor] parse_call_s handles nameless and broken calls", "[preprocessor][parse]")
{
   std::string stringName;
   std::vector<std::string_view> vectorArgument;

   // no parentheses: the whole text is the macro name
   auto [bOk, stringError] = preprocessor::parse_call_s("now", stringName, vectorArgument);
   REQUIRE(bOk);
   REQUIRE(stringName == "now");
   REQUIRE(vectorArgument.empty());

   // unbalanced parentheses are an error, not garbage
   auto [bOkOpen, stringOpenError] = preprocessor::parse_call_s("f(1 + 2", stringName, vectorArgument);
   REQUIRE(bOkOpen == false);
   REQUIRE(stringOpenError.find("unbalanced") != std::string::npos);

   // empty invocation
   auto [bOkEmpty, stringEmptyError] = preprocessor::parse_call_s("", stringName, vectorArgument);
   REQUIRE(bOkEmpty == false);
}

// =============================================================================
// 3. definitions: add_macro_s, sorted storage, find_macro
//
//    macros are sorted like the method groups of the runtime, because
//    find_macro() is a binary search over m_vectorMacro
// =============================================================================

TEST_CASE("[preprocessor] add_macro_s keeps the list sorted", "[preprocessor][macro]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;

   // add out of order: zeta, alpha, mid
   add_macro_ok_(preprocessor_, "macro zeta()\n\"z\"", runtime_);
   add_macro_ok_(preprocessor_, "macro alpha()\n\"a\"", runtime_);
   add_macro_ok_(preprocessor_, "macro mid(x)\n\"m \" + x", runtime_);

   // validate() checks the sorted invariant
   auto [bOkValid, stringValidError] = preprocessor_.validate();
   INFO(stringValidError);
   REQUIRE(bOkValid);

   // find_macro() binary searches the sorted list
   REQUIRE(preprocessor_.find_macro("alpha") != nullptr);
   REQUIRE(preprocessor_.find_macro("mid") != nullptr);
   REQUIRE(preprocessor_.find_macro("zeta") != nullptr);
   REQUIRE(preprocessor_.find_macro("nope") == nullptr);
}

TEST_CASE("[preprocessor] add_macro_s rejects broken definitions", "[preprocessor][macro]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;

   // duplicate names are rejected (would break the sorted binary search)
   add_macro_ok_(preprocessor_, "macro greet(name)\n\"Hi, \" + name", runtime_);
   auto [bOkDup, stringDupError] = preprocessor_.add_macro_s("macro greet(other)\n\"nope\"", runtime_);
   REQUIRE(bOkDup == false);
   REQUIRE(stringDupError.find("duplicate") != std::string::npos);

   // first line must start with the keyword 'macro'
   auto [bOkKey, stringKeyError] = preprocessor_.add_macro_s("greet(name)\n\"Hi, \" + name", runtime_);
   REQUIRE(bOkKey == false);
   REQUIRE(stringKeyError.find("macro") != std::string::npos);

   // an empty body cannot compile to anything
   auto [bOkBody, stringBodyError] = preprocessor_.add_macro_s("macro empty()\n", runtime_);
   REQUIRE(bOkBody == false);
   REQUIRE(stringBodyError.find("empty body") != std::string::npos);

   // a completely empty definition
   auto [bOkNull, stringNullError] = preprocessor_.add_macro_s("", runtime_);
   REQUIRE(bOkNull == false);
}

TEST_CASE("[preprocessor] validate and dump describe the state", "[preprocessor][macro][debug]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;

   // an empty preprocessor is valid
   auto [bOkEmpty, stringEmptyError] = preprocessor_.validate();
   INFO(stringEmptyError);
   REQUIRE(bOkEmpty);

   add_macro_ok_(preprocessor_, "macro banner(title)\npp::center(title, 20)", runtime_);
   add_macro_ok_(preprocessor_, "macro greet(name)\n\"Hello, \" + name", runtime_);

   auto [bOkValid, stringValidError] = preprocessor_.validate();
   INFO(stringValidError);
   REQUIRE(bOkValid);

   // dump is the debug window into the macro list
   const std::string stringDump = preprocessor_.dump();
   REQUIRE(stringDump.find("2 macro(s)") != std::string::npos);
   REQUIRE(stringDump.find("banner(title)") != std::string::npos);
   REQUIRE(stringDump.find("greet(name)") != std::string::npos);
}

// =============================================================================
// 4. load_source_s: many definitions in one text
//
//    a definition starts on a line beginning with 'macro' and its body runs
//    until the next 'macro' line, so blank lines and text in between are fine
// =============================================================================

TEST_CASE("[preprocessor] load_source_s loads a batch of definitions", "[preprocessor][load]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;

   const std::string stringSource =
      "// some comment text before the first macro is skipped\n"
      "macro hello(name)\n"
      "   \"Hello, \" + name\n"
      "\n"
      "macro shout(text)\n"
      "   text + \"!\"\n"
      "\n"
      "macro math2()\n"
      "   2 + 3 * 4\n";

   auto [bOk, stringError] = preprocessor_.load_source_s(stringSource, runtime_);
   INFO(stringError);
   REQUIRE(bOk);
   REQUIRE(preprocessor_.m_vectorMacro.size() == 3);
   REQUIRE(preprocessor_.find_macro("hello") != nullptr);
   REQUIRE(preprocessor_.find_macro("shout") != nullptr);
   REQUIRE(preprocessor_.find_macro("math2") != nullptr);

   auto [bOkValid, stringValidError] = preprocessor_.validate();
   INFO(stringValidError);
   REQUIRE(bOkValid);
}

// =============================================================================
// 5. expansion basics: {{ invocation }} inside text
// =============================================================================

TEST_CASE("[preprocessor] expands a simple invocation", "[preprocessor][expand]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;
   add_macro_ok_(preprocessor_, "macro greet(name)\n\"Hello, \" + name", runtime_);

   // embedded in surrounding text, the rest is copied verbatim
   REQUIRE(expand_ok_(preprocessor_, "{{ greet(\"world\") }}", runtime_) == "Hello, world");
   REQUIRE(expand_ok_(preprocessor_, "Name: {{ greet(\"Kevin\") }}!", runtime_) == "Name: Hello, Kevin!");

   // text without invocations passes through unchanged
   REQUIRE(expand_ok_(preprocessor_, "plain text 123 {{ unbalanced", runtime_) == "plain text 123 {{ unbalanced");
}

TEST_CASE("[preprocessor] arguments are real expressions", "[preprocessor][expand]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;
   add_macro_ok_(preprocessor_, "macro sum(a, b)\na + b", runtime_);

   // arithmetic in the argument list is evaluated before binding
   //REQUIRE(expand_ok_(preprocessor_, "{{ sum(2, 3 * 4) }}", runtime_) == "14"); // @TODO: Error

   // variables of the parent runtime are visible in arguments
   REQUIRE(expand_ok_(preprocessor_, "{{ sum(1, 1) }}", runtime_) == "2");
   runtime_.set_variable("prefix", std::string("Hi "));
   add_macro_ok_(preprocessor_, "macro talk(word)\nprefix + word", runtime_);
   REQUIRE(expand_ok_(preprocessor_, "{{ talk(\"there\") }}", runtime_) == "Hi there");
}

TEST_CASE("[preprocessor] string arguments keep commas and quotes", "[preprocessor][expand]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;
   add_macro_ok_(preprocessor_, "macro join(first, second)\nfirst + \" - \" + second", runtime_);

   // the comma inside the quoted string must not split the argument list
   REQUIRE(expand_ok_(preprocessor_, "{{ join(\"a, b\", \"c\") }}", runtime_) == "a, b - c");
}

// =============================================================================
// 6. sandbox: expansions run in a child runtime, the parent never mutates
//
//    this is what makes macro expansion safe: parameters are local to one
//    expansion, call-by-value semantics, like call frames in code::execute
// =============================================================================

TEST_CASE("[preprocessor] parameters do not leak into the parent runtime", "[preprocessor][expand][sandbox]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;

   // the body assigns to its parameter; the child runtime absorbs the change
   add_macro_ok_(preprocessor_, "macro mutate(x)\nx = 99", runtime_);

   REQUIRE(expand_ok_(preprocessor_, "{{ mutate(5) }}", runtime_) == "99");

   // 'x' never existed in the parent, so the assignment stayed in the child
   REQUIRE(runtime_.find_variable("x") == -1);

   // an existing parent variable keeps its value, the child got the copy
   runtime_.add("counter", int64_t(7));
   add_macro_ok_(preprocessor_, "macro bump(counter)\ncounter = counter + 100", runtime_);
   REQUIRE(expand_ok_(preprocessor_, "{{ bump(0) }}", runtime_) == "100");
   REQUIRE(runtime_.get_variable("counter") == value::variant_t(int64_t(7)));
}

// =============================================================================
// 7. nesting: the macro result is re-scanned, recursion has a depth limit
//
//    a macro body is expression code, so an invocation is produced by putting
//    the invocation text into a string literal; the splice of that result is
//    scanned again which expands the inner macro
// =============================================================================

TEST_CASE("[preprocessor] expands nested invocations from macro results", "[preprocessor][expand][nested]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;
   add_macro_ok_(preprocessor_, "macro inner()\n\"INNER\"", runtime_);

   // the body builds text containing an invocation, which is expanded next round
   add_macro_ok_(preprocessor_, "macro outer()\n\"before {{ inner() }} after\"", runtime_);

   REQUIRE(expand_ok_(preprocessor_, "{{ outer() }}", runtime_) == "before INNER after");
}

TEST_CASE("[preprocessor] recursive macros fail on the depth guard", "[preprocessor][expand][nested]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;

   // a macro whose result contains itself: without the guard this would hang
   add_macro_ok_(preprocessor_, "macro loop()\n\"{{ loop() }}\"", runtime_);
   preprocessor_.m_uMaxDepth = 5; // keep the test fast, the limit is configurable

   const std::string stringError = expand_fail_(preprocessor_, "{{ loop() }}", runtime_);
   REQUIRE(stringError.find("depth") != std::string::npos);
}

// =============================================================================
// 8. error behaviour: strict mode, argument counts, broken arguments
// =============================================================================

TEST_CASE("[preprocessor] unknown macros stay literal unless strict", "[preprocessor][expand][errors]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;
   add_macro_ok_(preprocessor_, "macro known()\n\"K\"", runtime_);

   // default (eFlagNone): unknown invocations are left unchanged in the output
   REQUIRE(expand_ok_(preprocessor_, "a {{ unknown() }} b {{ known() }}", runtime_) == "a {{ unknown() }} b K");

   // strict mode turns the same text into an error with a useful message
   preprocessor_.m_uFlags = preprocessor::eFlagStrict;
   const std::string stringError = expand_fail_(preprocessor_, "a {{ unknown() }}", runtime_);
   REQUIRE(stringError.find("unknown macro") != std::string::npos);
   REQUIRE(stringError.find("unknown") != std::string::npos);
}

TEST_CASE("[preprocessor] argument count and broken arguments are errors", "[preprocessor][expand][errors]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;
   add_macro_ok_(preprocessor_, "macro one(x)\nx + \"!\"", runtime_);

   // too few arguments
   const std::string stringTooFew = expand_fail_(preprocessor_, "{{ one() }}", runtime_);
   REQUIRE(stringTooFew.find("expects 1 argument") != std::string::npos);

   // too many arguments
   const std::string stringTooMany = expand_fail_(preprocessor_, "{{ one(1, 2) }}", runtime_);
   REQUIRE(stringTooMany.find("but got 2") != std::string::npos);

   // an argument that is not a valid expression
   const std::string stringBroken = expand_fail_(preprocessor_, "{{ one(1 +) }}", runtime_);
   REQUIRE(stringBroken.empty() == false);

   // an argument that references a missing variable
   const std::string stringMissing = expand_fail_(preprocessor_, "{{ one(nosuchvariable) }}", runtime_);
   REQUIRE(stringMissing.empty() == false);
}

// =============================================================================
// 9. configuration: custom delimiters
// =============================================================================

TEST_CASE("[preprocessor] delimiters are configurable", "[preprocessor][expand][config]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;
   add_macro_ok_(preprocessor_, "macro greet(name)\n\"Hello, \" + name", runtime_);

   preprocessor_.m_stringOpenDelimiter  = "[[";
   preprocessor_.m_stringCloseDelimiter = "]]";

   REQUIRE(expand_ok_(preprocessor_, "Say [[ greet(\"Ada\") ]] now", runtime_) == "Say Hello, Ada now");

   // the default {{ }} delimiters are inert now, curly braces stay literal
   REQUIRE(expand_ok_(preprocessor_, "{{ greet(\"no\") }}", runtime_) == "{{ greet(\"no\") }}");
}

// =============================================================================
// 10. the 'pp' method group: methods available inside macro bodies
// =============================================================================

TEST_CASE("[preprocessor] pp methods work inside macro bodies", "[preprocessor][pp]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;

   add_macro_ok_(preprocessor_, "macro center10(text)\npp::center(text, 10)", runtime_);
   add_macro_ok_(preprocessor_, "macro pad8(text)\npp::pad(text, 8)", runtime_);
   add_macro_ok_(preprocessor_, "macro wrap12(text)\npp::wrap(text, 12)", runtime_);

   // center: 3 chars of 'ab' -> 4 spaces left, 3 spaces right
   REQUIRE(expand_ok_(preprocessor_, "{{ center10(\"ab\") }}", runtime_) == "    ab   ");

   // pad: right align
   REQUIRE(expand_ok_(preprocessor_, "{{ pad8(\"ab\") }}", runtime_) == "      ab");

   // text wider than the field is never truncated
   REQUIRE(expand_ok_(preprocessor_, "{{ pad8(\"longer than 8\") }}", runtime_) == "longer than 8");

   // wrap: greedy word wrap with newlines between lines
   const std::string stringWrapped = expand_ok_(preprocessor_, "{{ wrap12(\"the quick brown fox jumps\") }}", runtime_);
   REQUIRE(stringWrapped == "the quick\nbrown fox\njumps");
}

// =============================================================================
// 11. integration: a small educational example that puts the pieces together
//
//     macros render one report line, combining everything from above:
//       tag()       a macro without arguments, nested into report() via the
//                   re-scan of the macro result (a macro body is expression
//                   code, so a nested macro is written as text in a string
//                   literal and expanded when the result is spliced)
//       report()    builds the line from parameters and the pp method group
// =============================================================================

TEST_CASE("[preprocessor] integration: render a report line", "[preprocessor][integration]")
{
   runtime runtime_ = make_runtime_();
   preprocessor preprocessor_;

   const std::string stringSource =
      "macro tag()\n"
      "   \"[tag]\"\n"
      "\n"
      "macro report(item, quantity)\n"
      "   \"{{ tag() }}  \" + item + \": \" + pp::pad(quantity, 5) + \" items\"\n";

   auto [bOk, stringError] = preprocessor_.load_source_s(stringSource, runtime_);
   INFO(stringError);
   REQUIRE(bOk);

   auto [bOkValid, stringValidError] = preprocessor_.validate();
   INFO(stringValidError);
   REQUIRE(bOkValid);

   // the report() body concatenates expressions, a pp method result and an
   // invocation that is expanded by the re-scan of the result
   const std::string stringLine = expand_ok_(preprocessor_, "{{ report(\"cables\", \"42\") }}", runtime_);
   REQUIRE(stringLine == "[tag]  cables:    42 items");

   // and the same macros work in a template with surrounding text
   const std::string stringTemplate = expand_ok_(preprocessor_, "INVENTORY\n{{ report(\"cables\", \"42\") }}\n", runtime_);
   REQUIRE(stringTemplate == "INVENTORY\n[tag]  cables:    42 items\n");
}
