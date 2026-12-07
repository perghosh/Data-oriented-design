// @FILE [tag: preprocessor, expression] [summary: Implementation of the expression based text preprocessor] [description: This source file implements macro parsing, sorted macro storage and the expansion of text invocations using the gd expression engine.] [name: gd_preprocessor.cpp] [type: source]

#include <algorithm>
#include <cctype>

#include "gd_preprocessor.h"

_GD_PREPROCESSOR_BEGIN

/// @brief true when the text is a valid identifier (letter or underscore first, then letters, digits, underscore)
static bool is_identifier_s(const std::string_view& stringName)
{
   if( stringName.empty() ) return false;

   auto isLetterOrUnderscore_ = [](char char_) { return (char_ >= 'a' && char_ <= 'z') || (char_ >= 'A' && char_ <= 'Z') || char_ == '_'; };
   auto isIdentChar_ = [&isLetterOrUnderscore_](char char_) { return isLetterOrUnderscore_(char_) || std::isdigit((unsigned char)char_) != 0; };

   if( isLetterOrUnderscore_(stringName[0]) == false ) return false;
   for( size_t u = 1; u < stringName.size(); ++u )
   {
      if( isIdentChar_(stringName[u]) == false ) return false;
   }
   return true;
}

/// @brief true when the character opens a string literal (' or ")
static bool is_string_start_s(const char char_)
{
   return char_ == '\'' || char_ == '"';
}


/** ---------------------------------------------------------------------------
 * @brief one macro is valid when its name and parameters are identifiers and its body compiled to statements
 */
std::pair<bool, std::string> macro::validate() const
{
   if( is_identifier_s(m_stringName) == false ) { return { false, "[macro::validate] - invalid macro name: '" + m_stringName + "'" }; }

   for( size_t u = 0; u < m_vectorParameter.size(); ++u )
   {
      if( is_identifier_s(m_vectorParameter[u]) == false ) { return { false, "[macro::validate] - invalid parameter name '" + m_vectorParameter[u] + "' in macro '" + m_stringName + "'" }; }
      for( size_t v = u + 1; v < m_vectorParameter.size(); ++v )
      {
         if( m_vectorParameter[u] == m_vectorParameter[v] ) { return { false, "[macro::validate] - duplicate parameter '" + m_vectorParameter[u] + "' in macro '" + m_stringName + "'" }; }
      }
   }

   if( m_code.empty() ) { return { false, "[macro::validate] - macro '" + m_stringName + "' has an empty or uncompiled body" }; }

   return { true, "" };
}

/** ---------------------------------------------------------------------------
 * @brief parse a macro header `name(param, ...)` into name and validated parameter list
 */
std::pair<bool, std::string> preprocessor::parse_header_s(std::string_view stringHeader, std::string& stringName, std::vector<std::string>& vectorParameter)
{
   vectorParameter.clear(); // ## start from an empty list so repeated calls with the same output do not accumulate

   std::vector<std::string_view> vectorArgument;
   auto [bOk, stringError] = parse_call_s(stringHeader, stringName, vectorArgument);
   if( bOk == false ) return { false, stringError };

   if( is_identifier_s(stringName) == false ) { return { false, "[preprocessor::parse_header_s] - invalid macro name: '" + stringName + "'" }; }

   for( const auto& stringArgument : vectorArgument )
   {
      std::string stringParameter(stringArgument);
      if( is_identifier_s(stringParameter) == false ) { return { false, "[preprocessor::parse_header_s] - invalid parameter name: '" + stringParameter + "' in macro '" + stringName + "'" }; }

      auto iterParameter = std::find(vectorParameter.begin(), vectorParameter.end(), stringParameter);
      if( iterParameter != vectorParameter.end() ) { return { false, "[preprocessor::parse_header_s] - duplicate parameter '" + stringParameter + "' in macro '" + stringName + "'" }; }

      vectorParameter.push_back(std::move(stringParameter));
   }

   return { true, "" };
}

/** ---------------------------------------------------------------------------
 * @brief split a macro invocation body `name(arg, ...)` into name and argument list
 *        the argument list is split on top-level commas only, parentheses and
 *        string literals are respected so nested calls and strings survive
 */
std::pair<bool, std::string> preprocessor::parse_call_s(std::string_view stringCall, std::string& stringName, std::vector<std::string_view>& vectorArgument)
{
   vectorArgument.clear();

   stringCall = code::trim_s(stringCall);
   if( stringCall.empty() ) { return { false, "[preprocessor::parse_call_s] - empty macro invocation" }; }

   const size_t uParenOpen = stringCall.find('(');
   if( uParenOpen == std::string_view::npos )
   {
      // ## no parameter list, the whole text is the macro name
      stringName = std::string(stringCall);
      return { true, "" };
   }

   stringName = std::string(code::trim_s(stringCall.substr(0, uParenOpen)));
   if( stringName.empty() ) { return { false, "[preprocessor::parse_call_s] - missing macro name before '('" }; }

   // ## find the matching ')' while skipping strings and nested parentheses
   size_t uParenClose = std::string_view::npos;
   {
      int iDepth = 1;
      for( size_t u = uParenOpen + 1; u < stringCall.size(); ++u )
      {
         if( is_string_start_s(stringCall[u]) )
         {
            const char* piszStringEnd = code::scan_string_end_s(stringCall.data() + u, stringCall.data() + stringCall.size());
            u += static_cast<size_t>(piszStringEnd - (stringCall.data() + u)) - 1;
            continue;
         }
         if( stringCall[u] == '(' ) { ++iDepth; }
         else if( stringCall[u] == ')' )
         {
            --iDepth;
            if( iDepth == 0 ) { uParenClose = u; break; }
         }
      }
   }
   if( uParenClose == std::string_view::npos ) { return { false, "[preprocessor::parse_call_s] - unbalanced parentheses in macro invocation: " + stringName }; }

   // ## split the argument list on top-level commas
   size_t uArgumentStart = uParenOpen + 1;
   int iDepth = 0;
   for( size_t u = uArgumentStart; u < uParenClose; ++u )
   {
      if( is_string_start_s(stringCall[u]) )
      {
         const char* piszStringEnd = code::scan_string_end_s(stringCall.data() + u, stringCall.data() + stringCall.size());
         u += static_cast<size_t>(piszStringEnd - (stringCall.data() + u)) - 1;
         continue;
      }
      if( stringCall[u] == '(' ) { ++iDepth; }
      else if( stringCall[u] == ')' ) { --iDepth; }
      else if( stringCall[u] == ',' && iDepth == 0 )
      {
         auto stringArgument = code::trim_s(stringCall.substr(uArgumentStart, u - uArgumentStart));
         if( stringArgument.empty() == false ) { vectorArgument.push_back(stringArgument); }
         uArgumentStart = u + 1;
      }
   }
   {
      auto stringArgument = code::trim_s(stringCall.substr(uArgumentStart, uParenClose - uArgumentStart));
      if( stringArgument.empty() == false ) { vectorArgument.push_back(stringArgument); }
   }

   return { true, "" };
}

/** ---------------------------------------------------------------------------
 * @brief parse one macro definition, compile its body and insert it sorted by name
 */
std::pair<bool, std::string> preprocessor::add_macro_s(const std::string_view& stringDefinition, runtime& runtime_)
{
   const char* piszBegin = stringDefinition.data();
   const char* piszEnd   = piszBegin + stringDefinition.size();
   if( piszBegin == piszEnd ) { return { false, "[preprocessor::add_macro_s] - empty macro definition" }; }

   // ## first line must be the header `macro name(param, ...)`
   const char* piszLineEnd = nullptr;
   auto stringLine = code::scan_line_end_s(piszBegin, piszEnd, &piszLineEnd);
   if( code::starts_with_keyword_s(stringLine, "macro") == false ) { return { false, "[preprocessor::add_macro_s] - definition must start with the 'macro' keyword" }; }

   auto [keyword_, rest_] = code::split_keyword_s(stringLine);
   macro macro_;
   auto [bOk, stringError] = parse_header_s(code::trim_s(rest_), macro_.m_stringName, macro_.m_vectorParameter);
   if( bOk == false ) return { false, stringError };

   // ## body is everything after the header line
   const char* piszBodyBegin = (piszLineEnd != nullptr && piszLineEnd < piszEnd) ? piszLineEnd + 1 : piszEnd;
   auto stringBody = std::string_view(piszBodyBegin, piszEnd);
   if( code::trim_s(stringBody).empty() ) { return { false, "[preprocessor::add_macro_s] - macro '" + macro_.m_stringName + "' has an empty body" }; }

   macro_.m_stringBody = std::string(stringBody);

   auto [bOkCode, stringCodeError] = macro_.m_code.compile(piszBodyBegin, piszEnd, runtime_);
   if( bOkCode == false ) { return { false, "[preprocessor::add_macro_s] - macro '" + macro_.m_stringName + "': " + stringCodeError }; }

   auto [bOkValid, stringValidError] = macro_.validate();
   if( bOkValid == false ) return { false, stringValidError };

   // ## keep the list sorted by name so find_macro() can binary search
   auto iterMacro = std::lower_bound(m_vectorMacro.begin(), m_vectorMacro.end(), macro_.m_stringName,
                                    [](const macro& macro_, const std::string& stringName) { return macro_.m_stringName < stringName; });
   if( iterMacro != m_vectorMacro.end() && iterMacro->m_stringName == macro_.m_stringName )
   {
      return { false, "[preprocessor::add_macro_s] - duplicate macro: '" + macro_.m_stringName + "'" };
   }
   m_vectorMacro.insert(iterMacro, std::move(macro_));

   return { true, "" };
}

/** ---------------------------------------------------------------------------
 * @brief parse a source with any number of macro definitions, each starting with a 'macro' line
 */
std::pair<bool, std::string> preprocessor::load_source_s(const std::string_view& stringSource, runtime& runtime_)
{
   const char* piszBegin = stringSource.data();
   const char* piszEnd   = piszBegin + stringSource.size();

   const char* piszCurrent = piszBegin;
   while( piszCurrent < piszEnd )
   {
      const char* piszLineEnd = nullptr;
      auto stringLine = code::scan_line_end_s(piszCurrent, piszEnd, &piszLineEnd);
      const char* piszNextLine = (piszLineEnd != nullptr && piszLineEnd < piszEnd) ? piszLineEnd + 1 : piszEnd;

      if( code::starts_with_keyword_s(stringLine, "macro") )
      {
         // ## body runs until the next line starting with 'macro' or the end of the source
         const char* piszBodyEnd = piszEnd;
         const char* piszScan = piszNextLine;
         while( piszScan < piszEnd )
         {
            const char* piszScanLineEnd = nullptr;
            auto stringScanLine = code::scan_line_end_s(piszScan, piszEnd, &piszScanLineEnd);
            if( code::starts_with_keyword_s(stringScanLine, "macro") ) { piszBodyEnd = piszScan; break; }
            piszScan = (piszScanLineEnd != nullptr && piszScanLineEnd < piszEnd) ? piszScanLineEnd + 1 : piszEnd;
         }

         auto [bOk, stringError] = add_macro_s(std::string_view(piszCurrent, piszBodyEnd), runtime_);
         if( bOk == false ) return { false, stringError };

         piszCurrent = piszBodyEnd;
         continue;
      }

      piszCurrent = piszNextLine;
   }

   return { true, "" };
}

/** ---------------------------------------------------------------------------
 * @brief find a macro by name, binary search requires the sorted list
 */
const macro* preprocessor::find_macro(const std::string_view& stringName) const
{
   auto iterMacro = std::lower_bound(m_vectorMacro.begin(), m_vectorMacro.end(), stringName,
                                    [](const macro& macro_, const std::string_view& stringName) { return macro_.m_stringName < stringName; });
   if( iterMacro != m_vectorMacro.end() && iterMacro->m_stringName == stringName ) { return &(*iterMacro); }
   return nullptr;
}

/** ---------------------------------------------------------------------------
 * @brief expand all `{{ ... }}` invocations in the input text
 *        each invocation is evaluated in a child runtime so the parent runtime
 *        is never mutated, results containing further invocations are expanded
 *        recursively up to m_uMaxDepth levels
 */
std::pair<bool, std::string> preprocessor::expand_s(const std::string_view& stringInput, std::string& stringOutput, runtime& runtime_, unsigned uDepth)
{
   if( uDepth == 0 ) { stringOutput.clear(); }
   if( uDepth > m_uMaxDepth ) { return { false, "[preprocessor::expand_s] - maximum expansion depth exceeded (" + std::to_string(m_uMaxDepth) + ")" }; }

   const char* piszBegin = stringInput.data();
   const char* piszEnd   = piszBegin + stringInput.size();
   const char* piszCurrent = piszBegin;

   while( piszCurrent < piszEnd )
   {
      // ## locate the next open delimiter
      auto stringOpen  = std::string_view(piszCurrent, piszEnd);
      size_t uOpen     = stringOpen.find(m_stringOpenDelimiter);
      if( uOpen == std::string_view::npos )
      {
         stringOutput.append(piszCurrent, piszEnd);
         break;
      }

      const char* piszOpenBegin  = piszCurrent + uOpen;
      stringOutput.append(piszCurrent, piszOpenBegin);

      // ## locate the close delimiter, an unterminated invocation stays literal
      auto stringRest  = std::string_view(piszOpenBegin + m_stringOpenDelimiter.size(), piszEnd);
      size_t uClose    = stringRest.find(m_stringCloseDelimiter);
      if( uClose == std::string_view::npos )
      {
         stringOutput.append(piszOpenBegin, piszEnd); // ## unterminated invocation stays literal, from the open delimiter on
         break;
      }

      const char* piszCloseBegin = piszOpenBegin + m_stringOpenDelimiter.size() + uClose;
      const char* piszNext       = piszCloseBegin + m_stringCloseDelimiter.size();

      // ## parse the invocation text between the delimiters
      auto stringCall = code::trim_s(std::string_view(piszOpenBegin + m_stringOpenDelimiter.size(), piszCloseBegin));
      std::string stringName;
      std::vector<std::string_view> vectorArgument;
      auto [bOkCall, stringErrorCall] = parse_call_s(stringCall, stringName, vectorArgument);
      if( bOkCall == false ) return { false, stringErrorCall };

      const macro* pmacro = find_macro(stringName);
      if( pmacro == nullptr )
      {
         if( (m_uFlags & eFlagStrict) != 0 ) { return { false, "[preprocessor::expand_s] - unknown macro: '" + stringName + "'" }; }
         stringOutput.append(piszOpenBegin, piszNext); // ## leave the unknown invocation unchanged
         piszCurrent = piszNext;
         continue;
      }

      if( vectorArgument.size() != pmacro->m_vectorParameter.size() )
      {
         return { false, "[preprocessor::expand_s] - macro '" + stringName + "' expects " + std::to_string(pmacro->m_vectorParameter.size())
                  + " argument(s) but got " + std::to_string(vectorArgument.size()) };
      }

      // ## child runtime with a copy of the parent state, parameters are bound after argument evaluation
      runtime runtimeChild;
      runtimeChild.m_vectorMethod = runtime_.get_methods();
      runtimeChild.clear_global();
      runtimeChild.m_vectorGlobal.reserve(runtime_.size_global());
      for( const auto& global_ : runtime_.m_vectorGlobal ) { runtimeChild.m_vectorGlobal.push_back(global_); } // ## global has no copy assignment, so copy element by element
      runtimeChild.m_functionFind = runtime_.m_functionFind;
      runtimeChild.set_all_variables(runtime_.get_all_variables());

      std::vector<value> vectorValueArgument;
      vectorValueArgument.reserve(vectorArgument.size());
      for( const auto& stringArgument : vectorArgument )
      {
         // ## parse the argument text into infix tokens, then compile to postfix,
         //    calculate_s only evaluates postfix notation (same pipeline as the engine one-liners)
         std::vector<token> vectorToken;
         auto [bOkParse, stringParseError] = token::parse_s(stringArgument, vectorToken, gd::expression::tag_formula{});
         if( bOkParse == false ) { return { false, "[preprocessor::expand_s] - argument of macro '" + stringName + "': " + stringParseError }; }

         std::vector<token> vectorTokenPostfix;
         auto [bOkCompile, stringCompileError] = token::compile_s(vectorToken, vectorTokenPostfix, gd::expression::tag_postfix{});
         if( bOkCompile == false ) { return { false, "[preprocessor::expand_s] - argument of macro '" + stringName + "': " + stringCompileError }; }

         value valueArgument;
         auto [bOkCalc, stringCalcError] = token::calculate_s(vectorTokenPostfix, &valueArgument, runtimeChild);
         if( bOkCalc == false ) { return { false, "[preprocessor::expand_s] - argument of macro '" + stringName + "': " + stringCalcError }; }

         vectorValueArgument.push_back(std::move(valueArgument));
      }

      for( size_t u = 0; u < pmacro->m_vectorParameter.size(); ++u )
      {
         int iIndex = runtimeChild.find_variable(pmacro->m_vectorParameter[u]);
         if( iIndex >= 0 ) { runtimeChild.set_variable(pmacro->m_vectorParameter[u], static_cast<value::variant_t&>(vectorValueArgument[u])); }
         else              { runtimeChild.add(pmacro->m_vectorParameter[u], static_cast<value::variant_t&>(vectorValueArgument[u])); }
      }

      // ## run the macro body and splice the result into the output
      value valueResult;
      auto [bOkExec, stringExecError] = pmacro->m_code.execute(runtimeChild, &valueResult);
      if( bOkExec == false ) { return { false, "[preprocessor::expand_s] - macro '" + stringName + "': " + stringExecError }; }

      auto [bOkExpand, stringExpandError] = expand_s(valueResult.as_string(), stringOutput, runtime_, uDepth + 1);
      if( bOkExpand == false ) return { false, stringExpandError };

      piszCurrent = piszNext;
   }

   return { true, "" };
}

/** ---------------------------------------------------------------------------
 * @brief check internal consistency: sorted names, no duplicates, valid parameters, compiled bodies
 */
std::pair<bool, std::string> preprocessor::validate() const
{
   for( size_t u = 1; u < m_vectorMacro.size(); ++u )
   {
      const macro& macroPrevious = m_vectorMacro[u - 1];
      const macro& macroCurrent  = m_vectorMacro[u];

      if( macroPrevious.m_stringName == macroCurrent.m_stringName ) { return { false, "[preprocessor::validate] - duplicate macro: '" + macroCurrent.m_stringName + "'" }; }
      if( macroPrevious.m_stringName > macroCurrent.m_stringName ) { return { false, "[preprocessor::validate] - macros not sorted: '" + macroPrevious.m_stringName + "' > '" + macroCurrent.m_stringName + "'" }; }
   }

   for( const macro& macro_ : m_vectorMacro )
   {
      auto [bOk, stringError] = macro_.validate();
      if( bOk == false ) return { false, stringError };
   }

   return { true, "" };
}

/** ---------------------------------------------------------------------------
 * @brief human readable list of all macros with their parameters and body size
 */
std::string preprocessor::dump() const
{
   std::string stringDump;
   stringDump += "preprocessor: " + std::to_string(m_vectorMacro.size()) + " macro(s), depth limit " + std::to_string(m_uMaxDepth) + "\n";
   for( const macro& macro_ : m_vectorMacro )
   {
      stringDump += "  macro " + macro_.m_stringName + "(";
      for( size_t u = 0; u < macro_.m_vectorParameter.size(); ++u )
      {
         if( u > 0 ) { stringDump += ", "; }
         stringDump += macro_.m_vectorParameter[u];
      }
      stringDump += ") - " + std::to_string(macro_.m_code.statement_count()) + " statement(s)\n";
   }
   return stringDump;
}

_GD_PREPROCESSOR_END
