// @FILE [tag: expression, code, jinja] [description: Jinja-like template compiler and renderer on top of the expression engine] [name: gd_expression_code_jinja.h] [type: header]
/**
 * @file gd_expression_code_jinja.h
 * @TAG #gd::expression
 *
 * @brief Jinja-like text templates evaluated with the expression engine.
 *
 * ## Design
 *
 * Same model as `code` (gd_expression_code.h): the template is compiled once
 * into a flat list of statements with jump indices, `render` walks that list
 * with a program counter. Expressions are tokenized with `token::parse_s`,
 * compiled with `token::compile_s` and evaluated with `token::calculate_s`.
 * A small expression tree sits on top of the postfix lists for the parts where
 * Jinja differs from the core engine: short circuit `and`/`or`, `not`,
 * comparisons and `~` concatenation.
 *
 * Template text is copied verbatim to the output, it never passes through the
 * expression parser. All token and text views point into one owned buffer that
 * is shared between copies of a compiled template.
 *
 * ## Template syntax
 *
 * | Tag                                          | Meaning                                                   |
 * |----------------------------------------------|-----------------------------------------------------------|
 * | `{{ expression }}`                           | write the value of the expression                         |
 * | `{% if c %}` `{% elif c %}` `{% else %}` `{% endif %}` | conditional blocks                              |
 * | `{% for i in range(stop) %}` `{% endfor %}`  | also `range(start, stop)` and `range(start, stop, step)`  |
 * | `{% for i = 1, i <= 3, 1 %}` `{% endfor %}`  | `code` style loop: init, condition, step (value or assignment) |
 * | `{% while c %}` `{% endwhile %}`             | loop while condition is truthy                            |
 * | `{% break %}` `{% continue %}`               | leave loop / go to next iteration                         |
 * | `{% set name = e %}`                         | assign runtime variable, `+=` `-=` `*=` `/=` `%=` work too |
 * | `{% do e %}`                                 | evaluate expression without output                        |
 * | `{% raw %}` ... `{% endraw %}`               | write content without processing                          |
 * | `{# comment #}`                              | ignored                                                   |
 * | `{%-` `-%}` `{{-` `-}}` `{#-` `-#}`          | strip whitespace before / after the tag                   |
 *
 * ## Expressions
 *
 * - Literals: integers, decimals, `'text'` / `"text"` (no escape sequences,
 *   use the other quote or triple quotes), `true`/`True`, `false`/`False`,
 *   `none`/`None`/`null`.
 * - Operators: `+ - * / % mod == != < <= > >= and or not && || ! ~` and the core
 *   bit operators `& ^ xor << >>`. `a | b` is a filter, not bitwise or.
 * - `not` has Python precedence: `not a == b` is `not (a == b)`.
 * - Functions come from the method tables registered in the runtime, for example
 *   `max(a, b)`, `str::toupper(name)`. Some core methods change the type,
 *   `max` and `min` return decimals for numbers (`max(2, 7)` writes `7.0`).
 * - Truthiness: none, `false`, `0`, `0.0` and `""` are false, everything else is
 *   true. `and` / `or` return one of their operands (`name or 'guest'`).
 * - Comparisons follow Python: `2 < 2.5` is true, `'1' == 1` is false.
 * - Arithmetic follows the core engine: the right operand is converted to the
 *   type of the left one, `1 + 2.5` is `3` and `2.5 + 1` is `3.5`.
 * - Inside function arguments, filter arguments and arithmetic the core rules
 *   apply to comparisons too.
 * - Methods and core operators that fail make `render` fail.
 *
 * ## Filters
 *
 * `value | name(args)` calls `name(value, args)`. Any registered method can be
 * used as a filter (`x | round`, `x | str::mid(1, 3)`), these short names are
 * also available when the method tables are registered:
 *
 * | Filter      | Method           | Filter      | Method           |
 * |-------------|------------------|-------------|------------------|
 * | `upper`     | `str::toupper`   | `length`    | `str::length`    |
 * | `lower`     | `str::tolower`   | `replace`   | `str::replace`   |
 * | `trim`      | `str::trim`      | `reverse`   | `str::reverse`   |
 * | `ltrim`     | `str::ltrim`     | `repeat`    | `str::repeat`    |
 * | `rtrim`     | `str::rtrim`     | `left`      | `str::left`      |
 * | `default`   | `coalesce`       | `right`     | `str::right`     |
 *
 * `default` replaces none values. Like Jinja's `StrictUndefined` an undefined
 * variable is a render error.
 *
 * ## Differences from Jinja
 *
 * No lists, dictionaries, member access (`a.b`, `loop.index`), `in`, `is`,
 * chained comparisons, macros, inheritance or autoescaping. `and`, `or`, `not`
 * and `~` work at the top level of an expression and in grouping parentheses,
 * not inside function arguments, filters or arithmetic (use `+` to join strings
 * there). `~` binds weaker than arithmetic. `set` and loop variables are written
 * to the runtime and remain after render.
 *
 * ## Sample
 *
 * @code
 * gd::expression::runtime runtime_;
 * runtime_.add( { static_cast<unsigned>(gd::expression::uMethodDefaultSize_g), gd::expression::pmethodDefault_g, "" } );
 * runtime_.add( { static_cast<unsigned>(gd::expression::uMethodStringSize_g), gd::expression::pmethodString_g, "str" } );
 * runtime_.add( "name", std::string("ada") );
 * runtime_.add( "count", int64_t(3) );
 *
 * gd::expression::code_jinja codeJinja;
 * auto result_ = codeJinja.compile( R"(Hello {{ name | upper }}!
 * {%- for i in range(1, count + 1) %}
 * - item {{ i }}
 * {%- endfor %})", runtime_ );
 *
 * std::string stringOutput;
 * if( result_.first == true ) { result_ = codeJinja.render( runtime_, &stringOutput ); }
 * // Hello ADA!
 * // - item 1
 * // - item 2
 * // - item 3
 * @endcode
 */

#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "gd_expression_code.h"

#ifndef _GD_EXPRESSION_BEGIN
#  define _GD_EXPRESSION_BEGIN namespace gd { namespace expression {
#  define _GD_EXPRESSION_END   } }
#endif

_GD_EXPRESSION_BEGIN

/** ---------------------------------------------------------------------------
 * @brief Compiles a Jinja-like template once and renders it many times.
 *
 * `compile` uses the runtime only to resolve filters and check argument counts.
 * `render` needs a runtime with the same method tables and the variables used by
 * the template.
 *
 * @CLASS [tag: expression, jinja] [pattern: interpreter, facade] [name: code_jinja] [summary: compile and render Jinja-like templates] [jump: code_jinja__]
 */
struct code_jinja
{
   /// @brief node in an expression tree, leaves hold core postfix tokens
   struct node
   {
      enum enumKind : uint8_t
      {
         eKindPostfix = 0,   ///< core postfix expression, evaluated with token::calculate_s
         eKindAnd,           ///< left if falsy, else right
         eKindOr,            ///< left if truthy, else right
         eKindNot,           ///< negated truthiness of left
         eKindEqual,         ///< `==` with bool and none support
         eKindNotEqual,      ///< `!=`
         eKindCompare,       ///< `<` `<=` `>` `>=`, numbers or strings
         eKindConcat,        ///< `~`, both operands converted to text
      };

      node& operator=(enumKind eKind) { m_eKind = eKind; return *this; }

      enumKind get_kind() const { return m_eKind; }
      uint32_t get_operator() const { return m_uOperator; }
      int32_t get_left() const { return m_iLeft; }
      int32_t get_right() const { return m_iRight; }
      const std::vector<token>& get_tokens() const { return m_vectorToken; }

      void set_operator(uint32_t uOperator) { m_uOperator = uOperator; }
      void set_left(int32_t iLeft) { m_iLeft = iLeft; }
      void set_right(int32_t iRight) { m_iRight = iRight; }
      void set_tokens(std::vector<token>&& vectorToken) { m_vectorToken = std::move(vectorToken); }

   enumKind m_eKind = eKindPostfix;
      uint32_t m_uOperator = 0;           ///< token::enumOperator for eKindCompare
      int32_t m_iLeft = -1;               ///< index into m_vectorNode
      int32_t m_iRight = -1;              ///< index into m_vectorNode
      std::vector<token> m_vectorToken;   ///< postfix tokens for eKindPostfix
   };

   /// @brief one compiled unit of the template
   struct statement
   {
      enum enumKind : uint8_t
      {
         eKindText = 0,      ///< write m_stringSource
         eKindOutput,        ///< write value of expression m_iNode
         eKindSet,           ///< assign m_stringName, m_uOperator is set for compound assignment
         eKindExpression,    ///< evaluate and discard
         eKindBranch,        ///< jump to m_iJump when condition m_iNode is falsy
         eKindJump,          ///< jump to m_iJump
         eKindRangeBegin,    ///< evaluate range( m_iNode, m_iNodeStop, m_iNodeStep ) and push loop state
         eKindRangeNext,     ///< assign next value to m_stringName or jump to m_iJump when done
         eKindRangeEnd,      ///< pop loop state
      };

      statement() {}
      statement(enumKind eKind) : m_eKind(eKind) {}
      statement(enumKind eKind, int32_t iJump) : m_eKind(eKind), m_iJump(iJump) {}
      statement(enumKind eKind, std::string_view stringSource) : m_eKind(eKind), m_stringSource(stringSource) {}

      statement& operator=(enumKind eKind) { m_eKind = eKind; return *this; }

      enumKind get_kind() const { return m_eKind; }
      uint32_t get_operator() const { return m_uOperator; }
      std::string_view get_name() const { return m_stringName; }
      std::string_view get_source() const { return m_stringSource; }
      int32_t get_jump() const { return m_iJump; }
      int32_t get_node() const { return m_iNode; }
      int32_t get_node_stop() const { return m_iNodeStop; }
      int32_t get_node_step() const { return m_iNodeStep; }

      void set_kind(enumKind eKind) { m_eKind = eKind; }
      void set_operator(uint32_t uOperator) { m_uOperator = uOperator; }
      void set_name(std::string_view stringName) { m_stringName = stringName; }
      void set_source(std::string_view stringSource) { m_stringSource = stringSource; }
      void set_jump(int32_t iJump) { m_iJump = iJump; }
      void set_node(int32_t iNode) { m_iNode = iNode; }
      void set_node_stop(int32_t iNodeStop) { m_iNodeStop = iNodeStop; }
      void set_node_step(int32_t iNodeStep) { m_iNodeStep = iNodeStep; }

   enumKind m_eKind = eKindText;
      uint32_t m_uOperator = 0;           ///< token::enumOperator for compound `set`
      int32_t m_iJump = -1;               ///< jump target, index into m_vectorStatement
      int32_t m_iNode = -1;               ///< expression (or range start)
      int32_t m_iNodeStop = -1;           ///< range stop
      int32_t m_iNodeStep = -1;           ///< range step
      std::string_view m_stringName;      ///< variable name for set and range loops
      std::string_view m_stringSource;    ///< literal text or expression source
   };

   // ## construction ----------------------------------------------------------

   code_jinja() {}

   // ## compile ---------------------------------------------------------------

   /// @brief compile template, replaces any previously compiled template
   std::pair<bool, std::string> compile(const std::string_view& stringTemplate, const runtime& runtime_);
   std::pair<bool, std::string> compile(const char* piszTemplate, const runtime& runtime_);
   std::pair<bool, std::string> compile(const char* piszBegin, const char* piszEnd, const runtime& runtime_);

   // ## render ----------------------------------------------------------------

   /// @brief render compiled template into pstringResult, unchanged on failure
   std::pair<bool, std::string> render(runtime& runtime_, std::string* pstringResult) const;

   // ## inspect ---------------------------------------------------------------

   bool empty() const { return m_vectorStatement.empty(); }
   size_t statement_count() const { return m_vectorStatement.size(); }
   std::string_view get_template() const { return m_pSource ? std::string_view(m_pSource.get(), m_uSourceLength) : std::string_view(); }
   void clear() { m_vectorStatement.clear(); m_vectorNode.clear(); m_pSource.reset(); m_uSourceLength = 0; }

   /** @name DEBUG
    *///@{
   std::string dump() const;
   //@}

   // ## internal --------------------------------------------------------------

   /// @brief tokenize an expression and apply keyword, literal and unary minus rewrites
   static std::pair<bool, std::string> tokenize_s(std::string_view stringExpression, std::vector<token>& vectorToken);
   /// @brief apply filters, validate and compile normalized infix tokens into an expression tree
   std::pair<bool, std::string> compile_expression(std::vector<token> vectorToken, const runtime& runtime_, int32_t* piNode);
   /// @brief build tree from validated infix tokens
   std::pair<bool, std::string> build_node(std::span<const token> spanToken, int32_t* piNode);
   /// @brief evaluate expression tree node
   std::pair<bool, std::string> evaluate(int32_t iNode, runtime& runtime_, value& valueResult) const;

   // ## attributes ------------------------------------------------------------

   std::shared_ptr<const char[]> m_pSource;  ///< owned template, views stay valid on copy and move
   size_t m_uSourceLength = 0;               ///< number of characters in m_pSource
   std::vector<statement> m_vectorStatement; ///< flat list of compiled statements
   std::vector<node> m_vectorNode;           ///< expression trees used by statements
};

inline std::pair<bool, std::string> code_jinja::compile(const std::string_view& stringTemplate, const runtime& runtime_)
{
   const char* piszBegin = stringTemplate.empty() ? "" : stringTemplate.data();
   return compile(piszBegin, piszBegin + stringTemplate.size(), runtime_);
}

inline std::pair<bool, std::string> code_jinja::compile(const char* piszTemplate, const runtime& runtime_)
{
   if( piszTemplate == nullptr ) { return { false, "[code_jinja::compile] null template pointer" }; }
   return compile(std::string_view(piszTemplate), runtime_);
}

_GD_EXPRESSION_END
