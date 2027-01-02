// @FILE [tag: expression, code, jinja] [description: Jinja-like template compiler and renderer on top of the expression engine] [name: gd_expression_code_jinja.cpp] [type: source]

// ### Jump table
// Search for `[jump: name]` markers below to navigate to important sections.
//
// - tokens__       Expression tokenizer: keywords, literals, spaced calls and unary minus.
// - expression__   Filters, validation, expression tree and value rules.
// - code_jinja__   code_jinja expression members.
// - compile__      Statement compiler and template scanner.
// - render__       Statement execution.
// - debug__        dump().

#include <algorithm>
#include <cctype>
#include <charconv>
#include <compare>
#include <exception>

#include "gd_expression_code_jinja.h"

_GD_EXPRESSION_BEGIN

namespace {

constexpr uint32_t uTypeOperator_g  = token::token_type_s("OPERATOR");
constexpr uint32_t uTypeValue_g     = token::token_type_s("VALUE");
constexpr uint32_t uTypeVariable_g  = token::token_type_s("VARIABLE");
constexpr uint32_t uTypeFunction_g  = token::token_type_s("FUNCTION");
constexpr uint32_t uTypeSeparator_g = token::token_type_s("SEPARATOR");
constexpr uint32_t uTypeSpecial_g   = token::token_type_s("SPECIAL_CHAR");

constexpr std::string_view stringWhitespace_g = " \t\r\n";

/// Jinja filter names that are not registered method names
struct filter_alias { std::string_view m_stringFilter; std::string_view m_stringMethod; };

constexpr filter_alias arrayFilterAlias_s[] = {
   { "default", "coalesce" },      { "left", "str::left" },          { "length", "str::length" },
   { "lower", "str::tolower" },    { "ltrim", "str::ltrim" },        { "repeat", "str::repeat" },
   { "replace", "str::replace" },  { "reverse", "str::reverse" },    { "right", "str::right" },
   { "rtrim", "str::rtrim" },      { "trim", "str::trim" },          { "upper", "str::toupper" },
};

// ----------------------------------------------------------------------------
// ## token helpers
// ----------------------------------------------------------------------------

bool is_type_g(const token& token_, uint32_t uType) { return token_.get_token_type() == uType; }
bool is_operator_g(const token& token_, std::string_view stringName) { return is_type_g(token_, uTypeOperator_g) && token_.get_name() == stringName; }
bool is_special_g(const token& token_, std::string_view stringName) { return is_type_g(token_, uTypeSpecial_g) && token_.get_name() == stringName; }
bool is_open_g(const token& token_) { return is_type_g(token_, uTypeFunction_g) || is_special_g(token_, "("); }
bool is_close_g(const token& token_) { return is_special_g(token_, ")"); }
bool is_sign_g(const token& token_) { return is_operator_g(token_, "-") || is_operator_g(token_, "+"); }

bool is_comparison_g(const token& token_)
{
   if( is_type_g(token_, uTypeOperator_g) == false ) return false;
   const auto stringName = token_.get_name();
   return stringName == "==" || stringName == "!=" || stringName == "<" || stringName == "<=" || stringName == ">" || stringName == ">=";
}

/// @brief index of the ")" that closes the group or call starting at uIndex, size() if missing
size_t find_close_g(std::span<const token> spanToken, size_t uIndex)
{
   int iDepth = 0;
   for( size_t u = uIndex; u < spanToken.size(); ++u )
   {
      if( is_open_g(spanToken[u]) == true ) { ++iDepth; }
      else if( is_close_g(spanToken[u]) == true && --iDepth == 0 ) { return u; }
   }
   return spanToken.size();
}

/// @brief index of the "(" or call that opens the group ending at uIndex, size() if missing
size_t find_open_g(std::span<const token> spanToken, size_t uIndex)
{
   int iDepth = 0;
   for( size_t u = uIndex + 1; u-- > 0; )
   {
      if( is_close_g(spanToken[u]) == true ) { ++iDepth; }
      else if( is_open_g(spanToken[u]) == true && --iDepth == 0 ) { return u; }
   }
   return spanToken.size();
}

/// @brief rightmost token outside parentheses that matches predicate, size() if none
template<typename PREDICATE>
size_t find_top_g(std::span<const token> spanToken, PREDICATE predicate_)
{
   int iDepth = 0;
   for( size_t u = spanToken.size(); u-- > 0; )
   {
      if( is_close_g(spanToken[u]) == true ) { ++iDepth; }
      else if( is_open_g(spanToken[u]) == true ) { --iDepth; }
      else if( iDepth == 0 && predicate_(spanToken[u]) == true ) { return u; }
   }
   return spanToken.size();
}

/// @brief split tokens at commas outside parentheses
std::vector<std::span<const token>> split_arguments_g(std::span<const token> spanToken)
{
   std::vector<std::span<const token>> vectorPart;
   size_t uBegin = 0;
   int iDepth = 0;
   for( size_t u = 0; u < spanToken.size(); ++u )
   {
      if( is_open_g(spanToken[u]) == true ) { ++iDepth; }
      else if( is_close_g(spanToken[u]) == true ) { --iDepth; }
      else if( iDepth == 0 && is_type_g(spanToken[u], uTypeSeparator_g) == true && spanToken[u].get_name() == "," )
      {
         vectorPart.push_back(spanToken.subspan(uBegin, u - uBegin));
         uBegin = u + 1;
      }
   }
   vectorPart.push_back(spanToken.subspan(uBegin));
   return vectorPart;
}

token make_function_g(std::string_view stringName)
{
   uint32_t uType = uTypeFunction_g;
   if( stringName.find(':') != std::string_view::npos ) { uType |= uint32_t(eFunctionNamespace); }
   return token(uType, stringName);
}

const method* find_method_g(const runtime& runtime_, std::string_view stringName)
{
   if( stringName.find(':') != std::string_view::npos ) return runtime_.find_method(stringName, tag_namespace{});
   return runtime_.find_method(stringName);
}

// ----------------------------------------------------------------------------
// ## tokenizer
// ----------------------------------------------------------------------------

// @API [tag: expression, jinja, tokens] [description: Normalize parsed tokens to jinja rules] [jump: tokens__]

/// @brief reject `a.b`, the core parser silently drops the part before the dot
std::pair<bool, std::string> check_member_access_g(std::string_view stringExpression)
{
   const char* piszPosition = stringExpression.data();
   const char* piszEnd = piszPosition + stringExpression.size();
   auto is_name_ = [](char iCharacter) { return std::isalnum(static_cast<unsigned char>(iCharacter)) != 0 || iCharacter == '_' || iCharacter == ':'; };

   while( piszPosition < piszEnd )
   {
      const char iCharacter = *piszPosition;
      if( iCharacter == '\'' || iCharacter == '"' ) { piszPosition = std::min(code::scan_string_end_s(piszPosition, piszEnd), piszEnd); continue; }
      if( std::isdigit(static_cast<unsigned char>(iCharacter)) != 0 )
      {
         while( piszPosition < piszEnd && (std::isdigit(static_cast<unsigned char>(*piszPosition)) != 0 || *piszPosition == '.') ) { ++piszPosition; }
         continue;
      }
      if( is_name_(iCharacter) == true )
      {
         while( piszPosition < piszEnd && is_name_(*piszPosition) == true ) { ++piszPosition; }
         if( piszPosition < piszEnd && *piszPosition == '.' ) return { false, "member access ('a.b') is not supported" };
         continue;
      }
      ++piszPosition;
   }
   return { true, "" };
}

/// @brief index past the value, variable, group, call or signed value starting at uIndex
size_t primary_end_g(std::span<const token> spanToken, size_t uIndex)
{
   if( uIndex >= spanToken.size() ) return uIndex;
   if( is_sign_g(spanToken[uIndex]) == true )
   {
      const size_t uEnd = primary_end_g(spanToken, uIndex + 1);
      return uEnd == uIndex + 1 ? uIndex : uEnd;
   }
   if( is_open_g(spanToken[uIndex]) == true ) return std::min(find_close_g(spanToken, uIndex) + 1, spanToken.size());
   return uIndex + 1;
}

/// @brief rewrite unary `-x` to `( x * -1 )`, multiplication keeps the type of x
void rewrite_unary_g(std::span<const token> spanToken, std::vector<token>& vectorOut)
{
   for( size_t u = 0; u < spanToken.size(); ++u )
   {
      const token& token_ = spanToken[u];
      const bool bUnary = vectorOut.empty() == true || is_type_g(vectorOut.back(), uTypeOperator_g) || is_type_g(vectorOut.back(), uTypeSeparator_g)
         || is_open_g(vectorOut.back()) || is_special_g(vectorOut.back(), "~");

      const size_t uEnd = (is_sign_g(token_) == true && bUnary == true) ? primary_end_g(spanToken, u + 1) : u + 1;
      if( is_sign_g(token_) == false || bUnary == false || uEnd <= u + 1 ) { vectorOut.push_back(token_); continue; }  // a sign without value is reported by validation

      const bool bNegate = token_.get_name() == "-";
      if( bNegate == true ) { vectorOut.emplace_back(uTypeSpecial_g, "("); }
      rewrite_unary_g(spanToken.subspan(u + 1, uEnd - u - 1), vectorOut);
      if( bNegate == true )
      {
         vectorOut.emplace_back(uTypeOperator_g, "*");
         vectorOut.emplace_back(uTypeValue_g + token::to_type_s(eValueTypeInteger, eTokenPartType), "-1");
         vectorOut.emplace_back(uTypeSpecial_g, ")");
      }
      u = uEnd - 1;
   }
}

// ----------------------------------------------------------------------------
// ## expressions
// ----------------------------------------------------------------------------

// @API [tag: expression, jinja] [description: Filters, validation and value rules] [jump: expression__]

/// @brief rewrite `value | filter(args)` to `filter( value, args )`, left to right
std::pair<bool, std::string> apply_filters_g(std::vector<token>& vectorToken, const runtime& runtime_)
{
   while( true )
   {
      const auto itPipe = std::find_if(vectorToken.begin(), vectorToken.end(), [](const token& token_) { return is_operator_g(token_, "|"); });
      if( itPipe == vectorToken.end() ) return { true, "" };

      const size_t uPipe = static_cast<size_t>(itPipe - vectorToken.begin());
      if( uPipe == 0 ) return { false, "missing value before '|'" };

      // ## value to filter is one operand, group or call that ends right before "|"
      size_t uBegin = uPipe - 1;
      if( is_close_g(vectorToken[uBegin]) == true ) { uBegin = find_open_g(vectorToken, uBegin); }
      else if( is_type_g(vectorToken[uBegin], uTypeValue_g) == false && is_type_g(vectorToken[uBegin], uTypeVariable_g) == false ) { uBegin = vectorToken.size(); }
      if( uBegin == vectorToken.size() ) return { false, "missing value before '|'" };

      const size_t uName = uPipe + 1;
      if( uName == vectorToken.size() || (is_type_g(vectorToken[uName], uTypeVariable_g) == false && is_type_g(vectorToken[uName], uTypeFunction_g) == false) )
      {
         return { false, "expected filter name after '|'" };
      }

      std::span<const token> spanArgument;
      size_t uNext = uName + 1;
      if( is_type_g(vectorToken[uName], uTypeFunction_g) == true )
      {
         const size_t uClose = find_close_g(vectorToken, uName);
         if( uClose == vectorToken.size() ) return { false, "missing ')'" };
         spanArgument = std::span<const token>(vectorToken).subspan(uName + 1, uClose - uName - 1);
         uNext = uClose + 1;
      }

      std::string_view stringName = vectorToken[uName].get_name();
      if( find_method_g(runtime_, stringName) == nullptr )
      {
         const auto itAlias = std::find_if(std::begin(arrayFilterAlias_s), std::end(arrayFilterAlias_s), [stringName](const filter_alias& alias_) { return alias_.m_stringFilter == stringName; });
         if( itAlias == std::end(arrayFilterAlias_s) || find_method_g(runtime_, itAlias->m_stringMethod) == nullptr )
         {
            return { false, "unknown filter '" + std::string(stringName) + "'" };
         }
         if( stringName == "default" && spanArgument.empty() == false && split_arguments_g(spanArgument).size() > 1 )
         {
            return { false, "filter 'default' takes one argument" };
         }
         stringName = itAlias->m_stringMethod;
      }

      std::vector<token> vectorCall;
      vectorCall.push_back(make_function_g(stringName));
      vectorCall.insert(vectorCall.end(), vectorToken.begin() + uBegin, vectorToken.begin() + uPipe);
      if( spanArgument.empty() == false )
      {
         vectorCall.emplace_back(uTypeSeparator_g, ",");
         vectorCall.insert(vectorCall.end(), spanArgument.begin(), spanArgument.end());
      }
      vectorCall.emplace_back(uTypeSpecial_g, ")");

      vectorToken.erase(vectorToken.begin() + uBegin, vectorToken.begin() + uNext);
      vectorToken.insert(vectorToken.begin() + uBegin, vectorCall.begin(), vectorCall.end());
   }
}

/// @brief check operand/operator order, parentheses and argument counts before the core compiler sees the tokens
std::pair<bool, std::string> validate_g(std::span<const token> spanToken, const runtime& runtime_)
{
   struct frame { const token* m_ptokenFunction; unsigned m_uCommaCount; };   // function is null for grouping parentheses
   std::vector<frame> vectorFrame;
   bool bExpectOperand = true;

   if( spanToken.empty() == true ) return { false, "empty expression" };

   for( size_t u = 0; u < spanToken.size(); ++u )
   {
      const token& token_ = spanToken[u];
      const std::string_view stringName = token_.get_name();
      auto error_ = [stringName](const char* piszMessage) -> std::pair<bool, std::string> { return { false, std::string(piszMessage) + " '" + std::string(stringName) + "'" }; };

      switch( token_.get_token_type() )
      {
      case uTypeValue_g:
      case uTypeVariable_g:
         if( bExpectOperand == false ) return error_("missing operator before");
         bExpectOperand = false;
         break;
      case uTypeFunction_g:
         if( bExpectOperand == false ) return error_("missing operator before");
         vectorFrame.push_back({ &token_, 0 });
         break;
      case uTypeSeparator_g:
         if( stringName != "," || bExpectOperand == true || vectorFrame.empty() == true || vectorFrame.back().m_ptokenFunction == nullptr ) return error_("unexpected");
         ++vectorFrame.back().m_uCommaCount;
         bExpectOperand = true;
         break;
      case uTypeSpecial_g:
         if( stringName == "(" )
         {
            if( bExpectOperand == false ) return error_("missing operator before");
            vectorFrame.push_back({ nullptr, 0 });
         }
         else if( stringName == ")" )
         {
            if( vectorFrame.empty() == true ) return error_("unexpected");
            const frame frame_ = vectorFrame.back();
            vectorFrame.pop_back();

            const bool bEmptyCall = bExpectOperand == true && frame_.m_ptokenFunction == &spanToken[u - 1];
            if( bExpectOperand == true && bEmptyCall == false ) return error_("missing value before");
            if( frame_.m_ptokenFunction != nullptr )
            {
               const auto stringFunction = frame_.m_ptokenFunction->get_name();
               const method* pmethod = find_method_g(runtime_, stringFunction);
               const unsigned uCount = bEmptyCall == true ? 0 : frame_.m_uCommaCount + 1;
               const bool bVarArgs = pmethod != nullptr && (pmethod->flags() & method::eFlagVarArgs) != 0;
               if( pmethod != nullptr && (bVarArgs == true ? uCount < pmethod->in_count() : uCount != pmethod->in_count()) )
               {
                  return { false, "'" + std::string(stringFunction) + "' expects " + (bVarArgs == true ? "at least " : "")
                     + std::to_string(pmethod->in_count()) + " argument(s), got " + std::to_string(uCount) };
               }
            }
            bExpectOperand = false;
         }
         else if( stringName == "~" )
         {
            if( bExpectOperand == true ) return error_("missing value before");
            bExpectOperand = true;
         }
         else { return error_("unsupported character"); }
         break;
      case uTypeOperator_g:
      {
         if( stringName == "!" )
         {
            if( bExpectOperand == false ) return error_("unexpected");
            break;
         }
         if( bExpectOperand == true ) return error_("missing value before");

         static constexpr std::string_view arrayOperator[] = { "+", "-", "*", "/", "%", "==", "!=", "<", "<=", ">", ">=", "&&", "||", "&", "^", "<<", ">>" };
         if( std::find(std::begin(arrayOperator), std::end(arrayOperator), stringName) == std::end(arrayOperator) )
         {
            if( stringName.back() == '=' ) return error_("assignment is not allowed, use '==' to compare, found");
            return error_("unsupported operator");
         }
         bExpectOperand = true;
         break;
      }
      default:
         return error_("unsupported token");
      }
   }

   if( bExpectOperand == true ) return { false, "incomplete expression" };
   if( vectorFrame.empty() == false ) return { false, "missing ')'" };
   return { true, "" };
}

bool is_number_g(const value& value_) { return value_.is_integer() || value_.is_double() || value_.is_bool(); }
int64_t to_number_integer_g(const value& value_) { return value_.is_bool() == true ? int64_t(value_.as_bool()) : value_.get_integer(); }
double to_number_double_g(const value& value_) { return value_.is_double() == true ? value_.get_double() : static_cast<double>(to_number_integer_g(value_)); }

/// @brief Python truthiness
bool is_truthy_g(const value& value_)
{
   if( value_.is_bool() == true ) return value_.as_bool();
   if( value_.is_integer() == true ) return value_.get_integer() != 0;
   if( value_.is_double() == true ) return value_.get_double() != 0.0;
   if( value_.is_string() == true ) return value_.get_string().empty() == false;
   if( value_.is_pointer() == true ) return value_.get_pointer() != nullptr;
   return false;
}

/// @brief equality as in Python, numbers compare by value and different types are unequal
bool is_equal_g(const value& valueLeft, const value& valueRight)
{
   if( is_number_g(valueLeft) == true && is_number_g(valueRight) == true )
   {
      if( valueLeft.is_double() == true || valueRight.is_double() == true ) return to_number_double_g(valueLeft) == to_number_double_g(valueRight);
      return to_number_integer_g(valueLeft) == to_number_integer_g(valueRight);
   }
   if( valueLeft.is_null() == true ) return valueRight.is_null();
   return valueLeft.m_value == valueRight.m_value;
}

/// @brief ordering comparison of two numbers or two strings
std::pair<bool, std::string> compare_g(uint32_t uOperator, const value& valueLeft, const value& valueRight, value& valueResult)
{
   std::partial_ordering order_ = std::partial_ordering::unordered;
   if( is_number_g(valueLeft) == true && is_number_g(valueRight) == true )
   {
      if( valueLeft.is_double() == true || valueRight.is_double() == true ) { order_ = to_number_double_g(valueLeft) <=> to_number_double_g(valueRight); }
      else { order_ = to_number_integer_g(valueLeft) <=> to_number_integer_g(valueRight); }
   }
   else if( valueLeft.is_string() == true && valueRight.is_string() == true ) { order_ = valueLeft.get_string() <=> valueRight.get_string(); }
   else { return { false, "cannot compare values with '" + std::string(token::operator_s(uOperator)) + "'" }; }

   switch( uOperator )
   {
   case token::eOperatorLessThan:         valueResult = value(order_ < 0); break;
   case token::eOperatorLessThanEqual:    valueResult = value(order_ <= 0); break;
   case token::eOperatorGreaterThan:      valueResult = value(order_ > 0); break;
   default:                               valueResult = value(order_ >= 0); break;
   }
   return { true, "" };
}

/// @brief text written to output, none is empty and decimals use the shortest form
std::string to_text_g(const value& value_)
{
   if( value_.is_string() == true ) return value_.get_string();
   if( value_.is_null() == true ) return {};
   if( value_.is_bool() == true ) return value_.as_bool() == true ? "true" : "false";
   if( value_.is_double() == true )
   {
      char piszBuffer[32];
      const auto resultConvert = std::to_chars(piszBuffer, piszBuffer + sizeof(piszBuffer), value_.get_double());
      std::string stringNumber(piszBuffer, resultConvert.ptr);
      if( stringNumber.find_first_of(".en") == std::string::npos ) { stringNumber += ".0"; } // 'n' for inf and nan
      return stringNumber;
   }
   return value_.as_string();
}

// ----------------------------------------------------------------------------
// ## statements
// ----------------------------------------------------------------------------

/// open control block while compiling
struct block
{
   enum enumKind { eKindIf, eKindWhile, eKindFor, eKindRange };

   enumKind m_eKind = eKindIf;
   int32_t m_iHead = -1;                  ///< loop: statement jumped to from end of body
   int32_t m_iBranch = -1;                ///< conditional jump waiting for its target
   bool m_bElse = false;
   code_jinja::statement m_statementStep; ///< step for `for i = 1, ...`
   std::vector<size_t> m_vectorEnd;       ///< jumps to block end (`if` branches and `break`)
   std::vector<size_t> m_vectorContinue;  ///< `continue` jumps
};

std::pair<bool, std::string> compile_text_g(code_jinja& codeJinja, std::string_view stringExpression, const runtime& runtime_, int32_t* piNode)
{
   std::vector<token> vectorToken;
   auto result_ = code_jinja::tokenize_s(stringExpression, vectorToken);
   if( result_.first == false ) return result_;
   return codeJinja.compile_expression(std::move(vectorToken), runtime_, piNode);
}

/// @brief compile `name = value` or compound `name += value`
std::pair<bool, std::string> compile_set_g(code_jinja& codeJinja, std::span<const token> spanToken, const runtime& runtime_, code_jinja::statement& statement_)
{
   if( spanToken.size() < 3 || is_type_g(spanToken[0], uTypeVariable_g) == false || is_type_g(spanToken[1], uTypeOperator_g) == false
      || (spanToken[1].get_name() != "=" && is_compound_assign_g(spanToken[1].get_name()) == false) )
   {
      return { false, "expected 'name = value'" };
   }

   statement_.set_kind(code_jinja::statement::eKindSet);
   statement_.set_name(spanToken[0].get_name());
   if( spanToken[1].get_name() != "=" ) { statement_.set_operator(token::operator_s(spanToken[1].get_name())); }
   int32_t iNode = statement_.get_node();
   auto result_ = codeJinja.compile_expression({ spanToken.begin() + 2, spanToken.end() }, runtime_, &iNode);
   statement_.set_node(iNode);
   return result_;
}

// @API [tag: expression, jinja, compile] [description: Compile one `{% %}` tag] [jump: compile__]

/// @brief compile the content of one `{% %}` tag into statements
std::pair<bool, std::string> compile_tag_g(code_jinja& codeJinja, std::vector<block>& vectorBlock, std::string_view stringKeyword, std::string_view stringExpression, const runtime& runtime_)
{
   using statement = code_jinja::statement;

   auto& vectorStatement = codeJinja.m_vectorStatement;
   auto next_ = [&vectorStatement]() { return static_cast<int32_t>(vectorStatement.size()); };
   auto add_ = [&vectorStatement, stringExpression](statement::enumKind eKind, int32_t iJump = -1)
      {
         vectorStatement.push_back({ eKind });
         vectorStatement.back().set_jump(iJump);
         vectorStatement.back().set_source(stringExpression);
         return vectorStatement.size() - 1;
      };
   auto patch_ = [&vectorStatement, &next_](const std::vector<size_t>& vectorIndex) { for( size_t uIndex : vectorIndex ) { vectorStatement[uIndex].set_jump(next_()); } };
   auto is_top_ = [&vectorBlock](block::enumKind eKind) { return vectorBlock.empty() == false && vectorBlock.back().m_eKind == eKind; };

   const bool bNoExpression = stringKeyword == "else" || stringKeyword == "endif" || stringKeyword == "endfor" || stringKeyword == "endwhile"
      || stringKeyword == "break" || stringKeyword == "continue";
   if( bNoExpression == true && stringExpression.empty() == false ) return { false, "unexpected text after '" + std::string(stringKeyword) + "'" };

   if( stringKeyword == "if" || stringKeyword == "while" )
   {
      block blockNew{ stringKeyword == "if" ? block::eKindIf : block::eKindWhile };
      blockNew.m_iHead = next_();
      blockNew.m_iBranch = next_();
      add_(statement::eKindBranch);
      int32_t iNode = vectorStatement.back().get_node();
      auto result_ = compile_text_g(codeJinja, stringExpression, runtime_, &iNode);
      vectorStatement.back().set_node(iNode);
      vectorBlock.push_back(std::move(blockNew));
      return result_;
   }

   if( stringKeyword == "elif" || stringKeyword == "else" )
   {
      if( is_top_(block::eKindIf) == false || vectorBlock.back().m_bElse == true ) return { false, "'" + std::string(stringKeyword) + "' without matching 'if'" };
      block& blockIf = vectorBlock.back();
      blockIf.m_vectorEnd.push_back(add_(statement::eKindJump));
      vectorStatement[blockIf.m_iBranch].set_jump(next_());
      if( stringKeyword == "else" ) { blockIf.m_bElse = true; blockIf.m_iBranch = -1; return { true, "" }; }

      blockIf.m_iBranch = next_();
      add_(statement::eKindBranch);
      int32_t iNode = vectorStatement.back().get_node();
      auto result_ = compile_text_g(codeJinja, stringExpression, runtime_, &iNode);
      vectorStatement.back().set_node(iNode);
      return result_;
   }

   if( stringKeyword == "endif" )
   {
      if( is_top_(block::eKindIf) == false ) return { false, "'endif' without matching 'if'" };
      if( vectorBlock.back().m_iBranch != -1 ) { vectorStatement[vectorBlock.back().m_iBranch].set_jump(next_()); }
      patch_(vectorBlock.back().m_vectorEnd);
      vectorBlock.pop_back();
      return { true, "" };
   }

   if( stringKeyword == "for" )
   {
      std::vector<token> vectorToken;
      auto result_ = code_jinja::tokenize_s(stringExpression, vectorToken);
      if( result_.first == false ) return result_;

      if( vectorToken.size() > 1 && is_type_g(vectorToken[1], uTypeVariable_g) == true && vectorToken[1].get_name() == "in" )
      {
         if( vectorToken.size() < 4 || is_type_g(vectorToken[0], uTypeVariable_g) == false || is_type_g(vectorToken[2], uTypeFunction_g) == false
            || vectorToken[2].get_name() != "range" || find_close_g(vectorToken, 2) != vectorToken.size() - 1 )
         {
            return { false, "expected 'for name in range(...)'" };
         }

         const auto vectorArgument = split_arguments_g(std::span<const token>(vectorToken).subspan(3, vectorToken.size() - 4));
         if( vectorArgument.size() > 3 ) return { false, "range() takes 1 to 3 arguments" };

         statement statementRange{ statement::eKindRangeBegin };
         statementRange.set_source(stringExpression);
         int32_t iNode = statementRange.get_node();
         int32_t iNodeStop = statementRange.get_node_stop();
         int32_t iNodeStep = statementRange.get_node_step();
         int32_t* ppiNode[] = { &iNode, &iNodeStop, &iNodeStep };
         const size_t uFirst = vectorArgument.size() == 1 ? 1 : 0;           // range(stop) has no start
         for( size_t u = 0; u < vectorArgument.size(); ++u )
         {
            result_ = codeJinja.compile_expression({ vectorArgument[u].begin(), vectorArgument[u].end() }, runtime_, ppiNode[uFirst + u]);
            if( result_.first == false ) return result_;
         }
         if( iNode == -1 ) { result_ = compile_text_g(codeJinja, "0", runtime_, &iNode); }
         if( result_.first == true && iNodeStep == -1 ) { result_ = compile_text_g(codeJinja, "1", runtime_, &iNodeStep); }
         statementRange.set_node(iNode);
         statementRange.set_node_stop(iNodeStop);
         statementRange.set_node_step(iNodeStep);
         vectorStatement.push_back(statementRange);

         block blockNew{ block::eKindRange };
         blockNew.m_iHead = next_();
         add_(statement::eKindRangeNext);
         vectorStatement.back().set_name(vectorToken[0].get_name());
         vectorBlock.push_back(std::move(blockNew));
         return result_;
      }

      // ## for name = start, condition, step
      const auto vectorPart = split_arguments_g(vectorToken);
      if( vectorPart.size() != 3 ) return { false, "expected 'for name in range(...)' or 'for name = start, condition, step'" };

      statement statementInit;
      statementInit.set_source(stringExpression);
      result_ = compile_set_g(codeJinja, vectorPart[0], runtime_, statementInit);
      if( result_.first == false ) return result_;

      block blockNew{ block::eKindFor };
      blockNew.m_statementStep.set_source(stringExpression);
      const auto spanStep = vectorPart[2];
      if( spanStep.size() > 1 && is_type_g(spanStep[1], uTypeOperator_g) == true && (spanStep[1].get_name() == "=" || is_compound_assign_g(spanStep[1].get_name()) == true) )
      {
         result_ = compile_set_g(codeJinja, spanStep, runtime_, blockNew.m_statementStep);
      }
      else                                                                     // bare value is added to the loop variable
      {
         blockNew.m_statementStep.set_kind(statement::eKindSet);
         blockNew.m_statementStep.set_operator(token::eOperatorAddAssign);
         blockNew.m_statementStep.set_name(statementInit.get_name());
         int32_t iNode = blockNew.m_statementStep.get_node();
         result_ = codeJinja.compile_expression({ spanStep.begin(), spanStep.end() }, runtime_, &iNode);
         blockNew.m_statementStep.set_node(iNode);
      }
      if( result_.first == false ) return result_;

      vectorStatement.push_back(statementInit);
      blockNew.m_iHead = next_();
      blockNew.m_iBranch = next_();
      add_(statement::eKindBranch);
      int32_t iNode = vectorStatement.back().get_node();
      result_ = codeJinja.compile_expression({ vectorPart[1].begin(), vectorPart[1].end() }, runtime_, &iNode);
      vectorStatement.back().set_node(iNode);
      vectorBlock.push_back(std::move(blockNew));
      return result_;
   }

   if( stringKeyword == "endfor" || stringKeyword == "endwhile" )
   {
      const bool bWhile = stringKeyword == "endwhile";
      if( bWhile == true ? is_top_(block::eKindWhile) == false : (is_top_(block::eKindFor) == false && is_top_(block::eKindRange) == false) )
      {
         return { false, "'" + std::string(stringKeyword) + "' without matching loop" };
      }

      block blockLoop = std::move(vectorBlock.back());
      vectorBlock.pop_back();

      int32_t iContinue = blockLoop.m_iHead;
      if( blockLoop.m_eKind == block::eKindFor ) { iContinue = next_(); vectorStatement.push_back(blockLoop.m_statementStep); }
      for( size_t uIndex : blockLoop.m_vectorContinue ) { vectorStatement[uIndex].set_jump(iContinue); }

      add_(statement::eKindJump, blockLoop.m_iHead);
      if( blockLoop.m_eKind == block::eKindRange )
      {
         vectorStatement[blockLoop.m_iHead].set_jump(next_());
         patch_(blockLoop.m_vectorEnd);                                        // break also has to pop the loop state
         add_(statement::eKindRangeEnd);
      }
      else
      {
         vectorStatement[blockLoop.m_iBranch].set_jump(next_());
         patch_(blockLoop.m_vectorEnd);
      }
      return { true, "" };
   }

   if( stringKeyword == "break" || stringKeyword == "continue" )
   {
      const auto itLoop = std::find_if(vectorBlock.rbegin(), vectorBlock.rend(), [](const block& block_) { return block_.m_eKind != block::eKindIf; });
      if( itLoop == vectorBlock.rend() ) return { false, "'" + std::string(stringKeyword) + "' outside of loop" };
      auto& vectorIndex = stringKeyword == "break" ? itLoop->m_vectorEnd : itLoop->m_vectorContinue;
      vectorIndex.push_back(add_(statement::eKindJump));
      return { true, "" };
   }

   if( stringKeyword == "set" )
   {
      std::vector<token> vectorToken;
      auto result_ = code_jinja::tokenize_s(stringExpression, vectorToken);
      if( result_.first == false ) return result_;
      statement statement_;
      statement_.set_source(stringExpression);
      result_ = compile_set_g(codeJinja, vectorToken, runtime_, statement_);
      vectorStatement.push_back(statement_);
      return result_;
   }

   if( stringKeyword == "do" )
   {
      add_(statement::eKindExpression);
      int32_t iNode = vectorStatement.back().get_node();
      auto result_ = compile_text_g(codeJinja, stringExpression, runtime_, &iNode);
      vectorStatement.back().set_node(iNode);
      return result_;
   }

   return { false, "unknown tag '" + std::string(stringKeyword) + "'" };
}

std::string_view trim_left_g(std::string_view stringText)
{
   const size_t uBegin = stringText.find_first_not_of(stringWhitespace_g);
   return uBegin == std::string_view::npos ? std::string_view() : stringText.substr(uBegin);
}

std::string_view trim_right_g(std::string_view stringText)
{
   const size_t uEnd = stringText.find_last_not_of(stringWhitespace_g);
   return uEnd == std::string_view::npos ? std::string_view() : stringText.substr(0, uEnd + 1);
}

/// @brief find the closing delimiter of a tag, quoted strings are skipped. nullptr if missing
const char* find_tag_end_g(const char* piszPosition, const char* piszEnd, char iClose, bool bSkipString)
{
   while( piszPosition + 1 < piszEnd )
   {
      if( piszPosition[0] == iClose && piszPosition[1] == '}' ) return piszPosition;
      if( bSkipString == true && (*piszPosition == '\'' || *piszPosition == '"') ) { piszPosition = std::min(code::scan_string_end_s(piszPosition, piszEnd), piszEnd); }
      else { ++piszPosition; }
   }
   return nullptr;
}

/// @brief match `{% endraw %}` starting at piszPosition, returns the position after it or nullptr
const char* match_endraw_g(const char* piszPosition, const char* piszEnd, bool* pbTrimBefore, bool* pbTrimAfter)
{
   std::string_view string_(piszPosition, static_cast<size_t>(piszEnd - piszPosition));
   if( string_.starts_with("{%") == false ) return nullptr;
   string_.remove_prefix(2);
   *pbTrimBefore = string_.starts_with('-');
   if( *pbTrimBefore == true ) { string_.remove_prefix(1); }
   string_ = trim_left_g(string_);
   if( string_.starts_with("endraw") == false ) return nullptr;
   string_ = trim_left_g(string_.substr(6));
   *pbTrimAfter = string_.starts_with('-');
   if( *pbTrimAfter == true ) { string_.remove_prefix(1); }
   if( string_.starts_with("%}") == false ) return nullptr;
   return string_.data() + 2;
}

} // anonymous namespace


// ===========================================================================
// code_jinja - expressions
// ===========================================================================

// @API [tag: expression, jinja] [description: code_jinja members] [jump: code_jinja__]

std::pair<bool, std::string> code_jinja::tokenize_s(std::string_view stringExpression, std::vector<token>& vectorToken)
{
   auto result_ = check_member_access_g(stringExpression);
   if( result_.first == false ) return result_;

   std::vector<token> vectorParsed;
   result_ = token::parse_s(stringExpression, vectorParsed, tag_formula{});
   if( result_.first == false ) return result_;

   std::vector<token> vectorNormal;
   vectorNormal.reserve(vectorParsed.size());
   for( const auto& token_ : vectorParsed )
   {
      const std::string_view stringName = token_.get_name();
      const bool bVariable = is_type_g(token_, uTypeVariable_g);
      const bool bFunction = is_type_g(token_, uTypeFunction_g);

      if( bVariable == true || bFunction == true )                            // keyword operators
      {
         std::string_view stringOperator;
         if( stringName == "and" ) { stringOperator = "&&"; }
         else if( stringName == "or" ) { stringOperator = "||"; }
         else if( stringName == "not" ) { stringOperator = "!"; }
         else if( stringName == "mod" ) { stringOperator = "%"; }
         else if( stringName == "xor" ) { stringOperator = "^"; }

         if( stringOperator.empty() == false )
         {
            vectorNormal.emplace_back(uTypeOperator_g, stringOperator);
            if( bFunction == true ) { vectorNormal.emplace_back(uTypeSpecial_g, "("); } // "not(" was read as a call
            continue;
         }
      }

      if( bVariable == true )                                                 // literals
      {
         const uint32_t uBoolean = uTypeValue_g + token::to_type_s(eValueTypeBoolean, eTokenPartType);
         if( stringName == "true" || stringName == "True" ) { vectorNormal.emplace_back(uBoolean, "true"); continue; }
         if( stringName == "false" || stringName == "False" ) { vectorNormal.emplace_back(uBoolean, "false"); continue; }
         if( stringName == "none" || stringName == "None" || stringName == "null" ) { vectorNormal.emplace_back(uTypeValue_g, "none"); continue; }
      }

      // the parser reads a sign that is not followed by a digit as a number
      if( is_type_g(token_, uTypeValue_g) == true && token_.get_value_type() != eValueTypeString && (stringName == "-" || stringName == "+") )
      {
         vectorNormal.emplace_back(uTypeOperator_g, stringName);
         continue;
      }

      if( is_special_g(token_, "(") == true && vectorNormal.empty() == false && is_type_g(vectorNormal.back(), uTypeVariable_g) == true ) // `max (a, b)`
      {
         vectorNormal.back() = make_function_g(vectorNormal.back().get_name());
         continue;
      }

      vectorNormal.push_back(token_);
   }

   vectorToken.clear();
   rewrite_unary_g(vectorNormal, vectorToken);
   return { true, "" };
}

std::pair<bool, std::string> code_jinja::compile_expression(std::vector<token> vectorToken, const runtime& runtime_, int32_t* piNode)
{
   auto result_ = apply_filters_g(vectorToken, runtime_);
   if( result_.first == false ) return result_;
   result_ = validate_g(vectorToken, runtime_);
   if( result_.first == false ) return result_;
   return build_node(vectorToken, piNode);
}

/**
 * @brief Build expression tree, splitting at the loosest binding operator first
 *
 * Order: `or`, `and`, `not`, comparisons, `~`. What is left is compiled to core
 * postfix tokens. Comparisons stay in the postfix list when bit operators with
 * lower core precedence are present.
 */
std::pair<bool, std::string> code_jinja::build_node(std::span<const token> spanToken, int32_t* piNode)
{
   while( spanToken.size() > 2 && is_special_g(spanToken.front(), "(") == true && find_close_g(spanToken, 0) == spanToken.size() - 1 )
   {
      spanToken = spanToken.subspan(1, spanToken.size() - 2);
   }

   node nodeNew;
   size_t uSplit = find_top_g(spanToken, [](const token& token_) { return is_operator_g(token_, "||"); });
   if( uSplit != spanToken.size() ) { nodeNew = node::eKindOr; }
   else
   {
      uSplit = find_top_g(spanToken, [](const token& token_) { return is_operator_g(token_, "&&"); });
      if( uSplit != spanToken.size() ) { nodeNew = node::eKindAnd; }
      else if( is_operator_g(spanToken.front(), "!") == true ) { nodeNew = node::eKindNot; uSplit = 0; }
      else
      {
         const bool bBitwise = find_top_g(spanToken, [](const token& token_) { return is_operator_g(token_, "&") || is_operator_g(token_, "<<") || is_operator_g(token_, ">>"); }) != spanToken.size();
         uSplit = bBitwise == true ? spanToken.size() : find_top_g(spanToken, is_comparison_g);
         if( uSplit != spanToken.size() )
         {
            nodeNew.set_operator(token::operator_s(spanToken[uSplit].get_name()));
            if( nodeNew.get_operator() == token::eOperatorEqual ) { nodeNew = node::eKindEqual; }
            else if( nodeNew.get_operator() == token::eOperatorNotEqual ) { nodeNew = node::eKindNotEqual; }
            else { nodeNew = node::eKindCompare; }
         }
         else
         {
            uSplit = find_top_g(spanToken, [](const token& token_) { return is_special_g(token_, "~"); });
            if( uSplit != spanToken.size() ) { nodeNew = node::eKindConcat; }
         }
      }
   }

   if( nodeNew.get_kind() != node::eKindPostfix )
   {
      if( nodeNew.get_kind() != node::eKindNot )
      {
         int32_t iLeft = nodeNew.get_left();
         auto result_ = build_node(spanToken.first(uSplit), &iLeft);
         nodeNew.set_left(iLeft);
         if( result_.first == false ) return result_;
      }
      int32_t iChild = nodeNew.get_kind() == node::eKindNot ? nodeNew.get_left() : nodeNew.get_right();
      auto result_ = build_node(spanToken.subspan(uSplit + 1), &iChild);
      if( nodeNew.get_kind() == node::eKindNot ) nodeNew.set_left(iChild); else nodeNew.set_right(iChild);
      if( result_.first == false ) return result_;
   }
   else
   {
      for( const auto& token_ : spanToken )
      {
         if( is_operator_g(token_, "!") || is_operator_g(token_, "&&") || is_operator_g(token_, "||") || is_special_g(token_, "~") )
         {
            return { false, "'and', 'or', 'not' and '~' are not supported inside function arguments, filters or arithmetic" };
         }
      }
      std::vector<token> vectorToken;
      auto result_ = token::compile_s({ spanToken.begin(), spanToken.end() }, vectorToken, tag_postfix{});
      nodeNew.set_tokens(std::move(vectorToken));
      if( result_.first == false ) return result_;
   }

   *piNode = static_cast<int32_t>(m_vectorNode.size());
   m_vectorNode.push_back(std::move(nodeNew));
   return { true, "" };
}

std::pair<bool, std::string> code_jinja::evaluate(int32_t iNode, runtime& runtime_, value& valueResult) const
{
   const node& node_ = m_vectorNode[iNode];

   if( node_.get_kind() == node::eKindPostfix )
   {
      const size_t uErrorCount = runtime_.m_stringError.size();
      vector_local<value, 8> vectorReturn;
      auto result_ = token::calculate_s(node_.get_tokens(), &vectorReturn, runtime_, tag_default{}); // tag_default never writes to the tokens
      if( result_.first == false ) return result_;
      if( runtime_.m_stringError.size() > uErrorCount ) return { false, runtime_.m_stringError.back() }; // core operators report here
      valueResult = vectorReturn.empty() == true ? value() : std::move(vectorReturn.back());
      return { true, "" };
   }

   auto result_ = evaluate(node_.get_left(), runtime_, valueResult);
   if( result_.first == false ) return result_;

   switch( node_.get_kind() )
   {
   case node::eKindAnd:
   case node::eKindOr:
      if( is_truthy_g(valueResult) == (node_.get_kind() == node::eKindAnd) ) return evaluate(node_.get_right(), runtime_, valueResult);
      return { true, "" };
   case node::eKindNot:
      valueResult = value(is_truthy_g(valueResult) == false);
      return { true, "" };
   default:
      break;
   }

   value valueRight;
   result_ = evaluate(node_.get_right(), runtime_, valueRight);
   if( result_.first == false ) return result_;

   if( node_.get_kind() == node::eKindConcat ) { valueResult = value(to_text_g(valueResult) + to_text_g(valueRight)); }
   else if( node_.get_kind() == node::eKindCompare ) { return compare_g(node_.get_operator(), valueResult, valueRight, valueResult); }
   else { valueResult = value(is_equal_g(valueResult, valueRight) == (node_.get_kind() == node::eKindEqual)); }

   return { true, "" };
}


// ===========================================================================
// code_jinja - template
// ===========================================================================

std::pair<bool, std::string> code_jinja::compile(const char* piszBegin, const char* piszEnd, const runtime& runtime_)
{
   if( piszBegin == nullptr || piszEnd < piszBegin ) return { false, "[code_jinja::compile] invalid template range" };

   clear();
   m_uSourceLength = static_cast<size_t>(piszEnd - piszBegin);
   auto pSource = std::make_shared<char[]>(m_uSourceLength + 1);               // zero initialized, so it is terminated
   std::copy(piszBegin, piszEnd, pSource.get());
   m_pSource = std::move(pSource);

   const char* piszSource = m_pSource.get();
   const char* piszPosition = piszSource;
   const char* piszSourceEnd = piszSource + m_uSourceLength;

   std::vector<block> vectorBlock;
   bool bTrimNext = false;                                                    // previous tag ended with '-'

   // ## error handling, returns false and clears the compiled statements
   auto fail_ = [this, piszSource](const char* piszAt, const std::string& stringMessage) -> std::pair<bool, std::string>
      {
         const auto uLine = 1 + std::count(piszSource, piszAt, '\n');
         std::string stringError = "[code_jinja::compile] line " + std::to_string(uLine) + ": " + stringMessage;
         clear();
         return { false, stringError };
      };

   // ## add text to the output, skipping empty strings
   auto add_text_ = [this](std::string_view stringText)
      {
         if( stringText.empty() == true ) return;
         m_vectorStatement.push_back({ statement::eKindText, stringText });
      };

   while( piszPosition < piszSourceEnd )
   {
      const char* piszTag = piszPosition;
      // ## find the next tag, skipping single '{' and '{{' that are not followed by '{', '%', or '#'
      while( piszTag + 1 < piszSourceEnd && (piszTag[0] != '{' || (piszTag[1] != '{' && piszTag[1] != '%' && piszTag[1] != '#')) ) { ++piszTag; }
      if( piszTag + 1 >= piszSourceEnd ) { piszTag = piszSourceEnd; }

      std::string_view stringText(piszPosition, static_cast<size_t>(piszTag - piszPosition)); // text before the tag
      if(bTrimNext == true) { stringText = trim_left_g(stringText); } // previous tag ended with '-'
      const bool bTrimBefore = piszTag + 2 < piszSourceEnd && piszTag[2] == '-'; // '{%-' or '{{-'
      if(bTrimBefore == true) { stringText = trim_right_g(stringText); }      // next tag starts with '-'
      add_text_(stringText);                                                  // add text before the tag
      if(piszTag == piszSourceEnd) break;                                     // no more tags

      const char iKind = piszTag[1];                                          // '{', '%', or '#'
      const char* piszBody = piszTag + (bTrimBefore == true ? 3 : 2);
      const char* piszBodyEnd = find_tag_end_g(piszBody, piszSourceEnd, iKind == '{' ? '}' : iKind, iKind != '#');
      if(piszBodyEnd == nullptr) return fail_(piszTag, std::string("unterminated '{") + iKind + "'"); // unterminated tag, failed to find the closing '}' or '%'
      piszPosition = piszBodyEnd + 2;                                         // position after the tag

      bTrimNext = piszBodyEnd > piszBody && piszBodyEnd[-1] == '-';
      if( bTrimNext == true ) { --piszBodyEnd; }
      if( iKind == '#' ) continue;

      std::string_view stringBody = trim_right_g(trim_left_g(std::string_view(piszBody, static_cast<size_t>(piszBodyEnd - piszBody))));

      if( iKind == '{' )
      {
         m_vectorStatement.push_back({ statement::eKindOutput, stringBody });
         int32_t iNode = m_vectorStatement.back().get_node();
         auto result_ = compile_text_g(*this, stringBody, runtime_, &iNode);
         m_vectorStatement.back().set_node(iNode);
         if( result_.first == false ) return fail_(piszTag, result_.second);
         continue;
      }

      size_t uKeywordLength = 0;
      while( uKeywordLength < stringBody.size() && std::isalpha(static_cast<unsigned char>(stringBody[uKeywordLength])) != 0 ) { ++uKeywordLength; }
      const std::string_view stringKeyword = stringBody.substr(0, uKeywordLength);
      const std::string_view stringExpression = trim_left_g(stringBody.substr(uKeywordLength));

      if( stringKeyword == "raw" && stringExpression.empty() == true )
      {
         const char* piszRaw = piszPosition;
         const char* piszAfter = nullptr;
         bool bTrimBeforeEnd = false;
         bool bTrimAfterEnd = false;
         const char* piszFind = piszRaw;
         for( ; piszFind < piszSourceEnd; ++piszFind )
         {
            piszAfter = match_endraw_g(piszFind, piszSourceEnd, &bTrimBeforeEnd, &bTrimAfterEnd);
            if( piszAfter != nullptr ) break;
         }
         if( piszAfter == nullptr ) return fail_(piszTag, "missing 'endraw'");

         std::string_view stringRaw(piszRaw, static_cast<size_t>(piszFind - piszRaw));
         if( bTrimNext == true ) { stringRaw = trim_left_g(stringRaw); }
         if( bTrimBeforeEnd == true ) { stringRaw = trim_right_g(stringRaw); }
         add_text_(stringRaw);
         bTrimNext = bTrimAfterEnd;
         piszPosition = piszAfter;
         continue;
      }

      auto result_ = compile_tag_g(*this, vectorBlock, stringKeyword, stringExpression, runtime_);
      if( result_.first == false ) return fail_(piszTag, result_.second);
   }

   if( vectorBlock.empty() == false )
   {
      static constexpr const char* arrayEnd[] = { "endif", "endwhile", "endfor", "endfor" };
      return fail_(piszSourceEnd, std::string("missing '") + arrayEnd[vectorBlock.back().m_eKind] + "'");
   }

   return { true, "" };
}


// ===========================================================================
// code_jinja - render
// ===========================================================================

// @API [tag: expression, jinja, render] [description: Execute compiled statements] [jump: render__]

std::pair<bool, std::string> code_jinja::render(runtime& runtime_, std::string* pstringResult) const
{
   if( pstringResult == nullptr ) return { false, "[code_jinja::render] result pointer is null" };

   struct range_state { int64_t m_iNext; int64_t m_iStop; int64_t m_iStep; };
   std::vector<range_state> vectorRange;
   std::string stringOutput;

   auto fail_ = [](const statement& statement_, const std::string& stringMessage) -> std::pair<bool, std::string>
      {
         return { false, "[code_jinja::render] '" + std::string(statement_.get_source()) + "': " + stringMessage };
      };

   size_t uCounter = 0;
   while( uCounter < m_vectorStatement.size() )
   {
      const statement& statement_ = m_vectorStatement[uCounter];

      try                                                                     // core operators and methods report some errors by throwing
      {
         value valueResult;
         if( statement_.get_node() >= 0 )
         {
            auto result_ = evaluate(statement_.get_node(), runtime_, valueResult);
            if( result_.first == false ) return fail_(statement_, result_.second);
         }

         switch( statement_.get_kind() )
         {
         case statement::eKindText:
            stringOutput += statement_.get_source();
            break;
         case statement::eKindOutput:
            stringOutput += to_text_g(valueResult);
            break;
         case statement::eKindSet:
            if( statement_.get_operator() != 0 )
            {
               const int iIndex = runtime_.find_variable(statement_.get_name());
               if( iIndex < 0 ) return fail_(statement_, "variable not found: " + std::string(statement_.get_name()));
               value valueLeft(runtime_.get_variable(static_cast<size_t>(iIndex)));
               const size_t uErrorCount = runtime_.m_stringError.size();
               std::string_view stringOperator = token::operator_s(statement_.get_operator());
               valueResult = evaluate_operator_g(stringOperator, valueLeft, valueResult, &runtime_);
               if( runtime_.m_stringError.size() > uErrorCount ) return fail_(statement_, runtime_.m_stringError.back());
            }
            runtime_.set_variable(statement_.get_name(), valueResult.m_value);
            break;
         case statement::eKindExpression:
            break;
         case statement::eKindBranch:
            if( is_truthy_g(valueResult) == false ) { uCounter = statement_.get_jump(); continue; }
            break;
         case statement::eKindJump:
            uCounter = statement_.get_jump();
            continue;
         case statement::eKindRangeBegin:
         {
            value valueStop;
            value valueStep;
            auto result_ = evaluate(statement_.get_node_stop(), runtime_, valueStop);
            if( result_.first == true ) { result_ = evaluate(statement_.get_node_step(), runtime_, valueStep); }
            if( result_.first == false ) return fail_(statement_, result_.second);
            if( valueResult.is_integer() == false || valueStop.is_integer() == false || valueStep.is_integer() == false ) return fail_(statement_, "range() requires integers");
            if( valueStep.get_integer() == 0 ) return fail_(statement_, "range() step must not be zero");
            vectorRange.push_back({ valueResult.get_integer(), valueStop.get_integer(), valueStep.get_integer() });
            break;
         }
         case statement::eKindRangeNext:
         {
            range_state& rangeState = vectorRange.back();
            const bool bDone = rangeState.m_iStep > 0 ? rangeState.m_iNext >= rangeState.m_iStop : rangeState.m_iNext <= rangeState.m_iStop;
            if( bDone == true ) { uCounter = statement_.get_jump(); continue; }
            runtime_.set_variable(statement_.get_name(), value::variant_t(rangeState.m_iNext));
            rangeState.m_iNext += rangeState.m_iStep;
            break;
         }
         case statement::eKindRangeEnd:
            vectorRange.pop_back();
            break;
         }
      }
      catch( const std::exception& exception_ )
      {
         return fail_(statement_, exception_.what());
      }

      ++uCounter;
   }

   *pstringResult = std::move(stringOutput);
   return { true, "" };
}


// ===========================================================================
// code_jinja - debug
// ===========================================================================

// @API [tag: expression, jinja, debug] [description: List compiled statements] [jump: debug__]

std::string code_jinja::dump() const
{
   static constexpr std::string_view arrayKind[] = { "text", "output", "set", "expression", "branch", "jump", "range_begin", "range_next", "range_end" };

   std::string stringResult;
   for( size_t u = 0; u < m_vectorStatement.size(); ++u )
   {
      const statement& statement_ = m_vectorStatement[u];
      stringResult += std::to_string(u) + " " + std::string(arrayKind[statement_.get_kind()]);
      if( statement_.get_name().empty() == false ) { stringResult += " " + std::string(statement_.get_name()); }
      if( statement_.get_jump() >= 0 ) { stringResult += " -> " + std::to_string(statement_.get_jump()); }
      if( statement_.get_source().empty() == false ) { stringResult += " | " + std::string(statement_.get_source()); }
      stringResult += "\n";
   }
   return stringResult;
}

_GD_EXPRESSION_END
