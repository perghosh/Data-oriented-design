// @FILE [tag: preprocessor, expression, method] [summary: Macro text preprocessor built on top of the expression engine] [description: This header defines a general text preprocessor. Macros are written in the expression syntax and expanded during text substitution.] [name: gd_preprocessor.h] [type: header]

/**
 * @file gd_preprocessor.h
 *
 * @brief A general text preprocessor where macros are evaluated with the gd
 *        expression engine instead of a C-style token pasting preprocessor.
 *
 * ## Design
 *
 * The preprocessor scans input text for macro invocations delimited by
 * `{{` and `}}` (configurable). Everything outside an invocation is copied
 * verbatim. An invocation evaluates its argument list as expression text,
 * binds the values to the macro parameters and executes the macro body with
 * `gd::expression::code`.
 *
 * ```
 * // macro definitions (loaded with load_source_s)
 * macro greet(name)
 *     "Hello, " + name
 *
 * macro banner(title)
 *     pp::center(title, 20)
 *
 * // input text (expanded with expand_s)
 * {{ greet("world") }}
 * {{ banner("Test") }}
 * ```
 *
 * ### Expansion rules
 *
 * - Arguments are evaluated in the parent runtime before parameters are
 *   bound, so a parameter is only visible inside its own macro body
 *   (call-by-value semantics).
 * - Each expansion runs in a child runtime holding a copy of the parent
 *   variables, methods and globals, so the parent runtime is never mutated.
 * - Macro bodies are re-scanned for further invocations up to
 *   m_uMaxDepth recursion levels, which guards against recursive macros.
 * - Unknown macros are left unchanged in the output, unless
 *   eFlagStrict is set, in which case expansion fails.
 *
 * | Area             | Methods                                                | Description                                    |
 * |------------------|--------------------------------------------------------|------------------------------------------------|
 * | macro            | (struct)                                               | One preprocessor macro: name, parameters, body.|
 * | Construction     | preprocessor()                                         | Default construction, flags start at eFlagNone.|
 * | Source           | add_macro_s(), load_source_s()                         | Add one macro or a batch of definitions.       |
 * | Query            | find_macro(), validate(), dump()                       | Lookup and debug inspection.                   |
 * | Expansion        | expand_s(), parse_call_s(), parse_header_s()           | Expand `{{ ... }}` invocations in text.        |
 */

#pragma once

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../expression/gd_expression.h"
#include "../expression/gd_expression_value.h"
#include "../expression/gd_expression_runtime.h"
#include "../expression/gd_expression_code.h"
#include "../expression/gd_expression_token.h"

#ifndef _GD_PREPROCESSOR_BEGIN
#  define _GD_PREPROCESSOR_BEGIN namespace gd { namespace preprocessor {
#  define _GD_PREPROCESSOR_END   } }
#endif

_GD_PREPROCESSOR_BEGIN

// ## type aliases to the expression engine types used here
using value   = gd::expression::value;
using runtime = gd::expression::runtime;
using code    = gd::expression::code;
using token   = gd::expression::token;
using method  = gd::expression::method;

/** ---------------------------------------------------------------------------
 * @brief One preprocessor macro: name, parameters and compiled body.
 *
 * The body is compiled once with `code::compile_s` style compilation at
 * definition time and executed with `code::execute` during expansion.
 *
 * @CLASS [tag: preprocessor] [pattern: value] [name: macro] [summary: one macro definition with compiled body] [jump: macro__]
 */
struct macro
{
   // ## construction ----------------------------------------------------------

   macro() {}

   // copy
   macro(const macro& o)            = default;
   macro(macro&& o) noexcept        = default;

   // assign
   macro& operator=(const macro& o) = default;
   macro& operator=(macro&& o)      = default;

   ~macro() {}

   /// @brief true when name and all parameters are valid identifiers and the body compiled
   std::pair<bool, std::string> validate() const;

   // ## attributes ------------------------------------------------------------

   std::string                  m_stringName;         ///< macro name, unique and sorted within the preprocessor
   std::vector<std::string>     m_vectorParameter;    ///< parameter names in declaration order
   std::string                  m_stringBody;         ///< raw body text as written in the source
   code                         m_code;               ///< compiled body, executed during expansion
};

/** ---------------------------------------------------------------------------
 * @brief Text preprocessor that expands `{{ macro(args) }}` invocations.
 *
 * Macros are added with add_macro_s() / load_source_s() and kept sorted by
 * name so find_macro() can use a binary search, mirroring the method groups
 * of the expression runtime.
 *
 * @CLASS [tag: preprocessor] [pattern: facade, composite] [name: preprocessor] [pattern: container] [summary: expand text macros with the expression engine] [jump: preprocessor__]
 */
struct preprocessor
{
   enum enumFlags : uint8_t
   {
      eFlagNone   = 0x00,  ///< default behaviour, unknown macros are left unchanged
      eFlagStrict = 0x01,  ///< unknown macros in the input text are an error
   };

   // ## construction ----------------------------------------------------------

   preprocessor() {}

   // copy
   preprocessor(const preprocessor& o)            = default;
   preprocessor(preprocessor&& o) noexcept        = default;

   // assign
   preprocessor& operator=(const preprocessor& o) = default;
   preprocessor& operator=(preprocessor&& o)      = default;

   ~preprocessor() {}

   // ## source ----------------------------------------------------------------

   /// @brief parse one macro definition and insert it, keeping the list sorted
   ///        definition format: first line `macro name(param, ...)`, remaining lines are the body
   /// @param stringDefinition full text of one macro definition
   /// @param runtime_         runtime used to compile the body (method lookup at compile time)
   std::pair<bool, std::string> add_macro_s(const std::string_view& stringDefinition, runtime& runtime_);

   /// @brief parse a source with any number of macro definitions separated by blank lines
   ///        every definition must start with a line beginning with the keyword `macro`
   std::pair<bool, std::string> load_source_s(const std::string_view& stringSource, runtime& runtime_);

   // ## query -----------------------------------------------------------------

   /// @brief find a macro by name, binary search requires the sorted list
   /// @return pointer to the macro or nullptr when not found
   const macro* find_macro(const std::string_view& stringName) const;

   /** @name DEBUG
    *///@{
   /// @brief check internal consistency: sorted names, no duplicates, valid parameters, compiled bodies
   /// @return { true, "" } when valid, otherwise { false, description of the first problem }
   std::pair<bool, std::string> validate() const;

   /// @brief human readable list of all macros with their parameters and body size
   std::string dump() const;
   //@}

   // ## expansion -------------------------------------------------------------

   /// @brief expand all `{{ ... }}` invocations in the input text
   ///        results are appended; on first call (uDepth == 0) the output is cleared
   /// @param stringInput  text to scan for macro invocations
   /// @param stringOutput receives the expanded text
   /// @param runtime_     parent runtime providing variables, methods and globals
   /// @param uDepth       current expansion depth, recursion guard against recursive macros
   std::pair<bool, std::string> expand_s(const std::string_view& stringInput, std::string& stringOutput, runtime& runtime_, unsigned uDepth = 0);

   // ## free (static) functions -----------------------------------------------

   /// @brief split a macro invocation body `name(arg, ...)` into name and argument list
   ///        parentheses and string literals are respected when splitting arguments
   static std::pair<bool, std::string> parse_call_s(std::string_view stringCall, std::string& stringName, std::vector<std::string_view>& vectorArgument);

   /// @brief split a macro header `name(param, ...)` into name and parameter list
   ///        parameter names must be valid identifiers and must not repeat
   static std::pair<bool, std::string> parse_header_s(std::string_view stringHeader, std::string& stringName, std::vector<std::string>& vectorParameter);

   // ## attributes ------------------------------------------------------------

   uint8_t             m_uFlags             = eFlagNone; ///< behaviour flags, see enumFlags
   std::vector<macro>  m_vectorMacro;                    ///< all macros, sorted by name, binary search ready
   std::string         m_stringOpenDelimiter   = "{{";   ///< text that starts a macro invocation
   std::string         m_stringCloseDelimiter  = "}}";   ///< text that ends a macro invocation
   unsigned            m_uMaxDepth           = 32;       ///< maximum nested expansion depth before failing
};

_GD_PREPROCESSOR_END
