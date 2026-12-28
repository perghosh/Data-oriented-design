// @FILE [tag: expression, code] [description: Implementation of expression code functionality] [name: gd_expression_code.cpp] [type: source]
/**
 * @file gd_expression_code.cpp
 * @brief Implementation of the flat-bytecode program container `code`.
 *
 * ### Compilation overview
 *
 * The compiler is a single forward pass over the source text.  It reads one
 * logical line at a time (newline or semicolon terminated, strings skipped).
 * Each line is classified by its leading keyword:
 *
 *   - Plain expression  -> `eKindExpr`
 *   - `if <cond>`       -> `eKindIf`  (jump patched when matching `end` / `else` is found)
 *   - `else`            -> `eKindElseJump` (jump patched when next `end` is found)
 *   - `while <cond>`    -> `eKindWhile` (jump patched when matching `end` is found)
 *   - `for <v>=<s>,<l>,<step>` -> three statements: `eKindForInit`, `eKindForCond`, `eKindForStep`
 *   - `begin`           -> opens a block (recorded on a block stack)
 *   - `end`             -> closes the innermost block, patches pending jumps
 *   - `break`           -> `eKindBreak`  (jump patched when enclosing loop's `end` is found)
 *   - `continue`        -> `eKindContinue` (jump is set immediately to the loop head)
 *
 * Jump targets are resolved by a small backpatch stack that is O(nesting depth)
 * in memory — no heap allocation beyond the statement vector itself.
 *
 * ### Execution overview
 *
 * `execute` walks `m_vectorStatement` with an integer program-counter.
 * Each statement kind does at most one `token::calculate_s` call and one
 * integer write.  The inner loop is a plain `switch`.
 */

#include <array>
#include <cstring>
#include <stack>
#include <stdexcept>
#include <string>
#include <tuple>

#include "gd_expression_code.h"

_GD_EXPRESSION_BEGIN

// ===========================================================================
// Internal helpers (file-private)
// ===========================================================================

namespace {

   // Character classification bits
   constexpr uint8_t WHITESPACE_BIT = 0x01;                 // space, tab, \r, \f, \v, ;
   constexpr uint8_t STRING_DELIMITER_BIT = 0x02;           // ' and "
   constexpr uint8_t STRING_NEWLINE_BIT = 0x04;             // \n and ;
   constexpr uint8_t STRING_IDENTIFIER_START_BIT = 0x08;    // A-Z a-z _
   constexpr uint8_t STRING_IDENTIFIER_BIT = 0x10;          // A-Z a-z _ 0-9
   constexpr uint8_t KEYWORD_START_BIT = 0x20;              // b, c, e, f, i, r, w

   // 256-byte lookup table (fits comfortably in L1 cache)
   constexpr std::array<uint8_t, 256> arrayRawCharClass_s =
   {
      // 0x00 - 0x1F  (control characters)
      0,0,0,0,0,0,0,0,
      0, WHITESPACE_BIT, STRING_NEWLINE_BIT, WHITESPACE_BIT, WHITESPACE_BIT, WHITESPACE_BIT, 0, 0,   // 8:\b  9:\t  10:\n  11:\v  12:\f  13:\r

      0,0,0,0,0,0,0,0,
      0,0,0,0,0,0,0,0,

      // 0x20 - 0x7E  (printable ASCII)
      WHITESPACE_BIT, 0, STRING_DELIMITER_BIT, 0,0,0,0, STRING_DELIMITER_BIT,  // 32:' '   34:'"'   39:'\''
      0,0,0,0,0,0,0,0,                                                         // 40-47: ( ) * + , - . /

      0,0,0,0,0,0,0,0,                                                         // 48-55: 0-7
      0,0,0, STRING_NEWLINE_BIT, 0,0,0,0,                                      // 56-63: 8 9 : ; < = > ?     ← ; has STRING_NEWLINE_BIT

      0,0,0,0,0,0,0,0,                                                         // 64-71: @ A-G
      0,0,0,0,0,0,0,0,                                                         // 72-79: H-O
      0,0,0,0,0,0,0,0,                                                         // 80-87: P-W
      0,0,0,0,0,0,0,0,                                                         // 88-95: X-Z [ \ ] ^ _

      0,0,0,0,0,0,0,0,                                                         // 96-103: ` a-g
      0,0,0,0,0,0,0,0,                                                         // 104-111: h-o
      0,0,0,0,0,0,0,0,                                                         // 112-119: p-w
      0,0,0,0,0,0,0,0,                                                         // 120-127: x-z { | } ~ DEL

      // 0x80 - 0xFF  (extended / non-ASCII) → treat as non-whitespace, non-delimiter
      0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
      0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
      0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
      0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
      0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
      0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
      0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
      0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0
   };

   consteval void fill_(std::array<uint8_t, 256>& array_) noexcept
   {
      auto mark_ = [&](unsigned uLow, unsigned uHigh, uint8_t uFlags) noexcept {
         for(unsigned u = uLow; u <= uHigh; ++u) array_[u] |= uFlags;
         };

      mark_('A', 'Z', (STRING_IDENTIFIER_START_BIT | STRING_IDENTIFIER_BIT));
      mark_('a', 'z', (STRING_IDENTIFIER_START_BIT | STRING_IDENTIFIER_BIT));
      mark_('_', '_', (STRING_IDENTIFIER_START_BIT | STRING_IDENTIFIER_BIT));
      mark_('0', '9', STRING_IDENTIFIER_BIT);

      mark_('b', 'b', KEYWORD_START_BIT);
      mark_('c', 'c', KEYWORD_START_BIT);
      mark_('e', 'e', KEYWORD_START_BIT);
      mark_('f', 'f', KEYWORD_START_BIT);
      mark_('i', 'i', KEYWORD_START_BIT);
      mark_('r', 'r', KEYWORD_START_BIT);
      mark_('w', 'w', KEYWORD_START_BIT);
   }

   consteval std::array<uint8_t, 256> build_() noexcept
   {
      auto array_ = arrayRawCharClass_s;
      fill_(array_);
      return array_;
   }

   /// Fill the lookup table with identifier bits
   constexpr std::array<uint8_t, 256> arrayCharClass_s = build_();

   [[nodiscard]] inline bool is_whitespace(char iChar) noexcept
   {
      return (arrayCharClass_s[static_cast<unsigned char>(iChar)] & WHITESPACE_BIT) != 0;
   }

   [[nodiscard]] inline constexpr bool is_newline(char iChar) noexcept
   {
      return (arrayCharClass_s[static_cast<unsigned char>(iChar)] & STRING_NEWLINE_BIT) != 0;
   }

   [[nodiscard]] inline bool is_string_delimiter(char iChar) noexcept
   {
      return (arrayCharClass_s[static_cast<unsigned char>(iChar)] & STRING_DELIMITER_BIT) != 0;
   }

   [[nodiscard]] inline constexpr bool is_identifier_start(char iChar) noexcept
   {
      return (arrayCharClass_s[static_cast<unsigned char>(iChar)] & STRING_IDENTIFIER_START_BIT) != 0;
   }

   [[nodiscard]] inline constexpr bool is_identifier(char iChar) noexcept
   {
      return (arrayCharClass_s[static_cast<unsigned char>(iChar)] & STRING_IDENTIFIER_BIT) != 0;
   }

   [[nodiscard]] inline constexpr bool is_alphabetic(char iChar) noexcept
   {
      return is_identifier_start(iChar);
   }

   [[nodiscard]] inline constexpr bool is_keyword_start(char iChar) noexcept
   {
      return (arrayCharClass_s[static_cast<unsigned char>(iChar)] & KEYWORD_START_BIT) != 0;
   }

   static_assert(is_newline(';') == true);

   /// Split a for header "init, condition, step" at top-level commas (not inside strings or parentheses).
   /// @return number of parts found (3 is valid), parts are trimmed
   inline size_t split_for_header_s(std::string_view stringHeader, std::string_view* pstringPart)
   {
      size_t uCount = 0;
      size_t uStart = 0;
      int iDepth = 0;
      for(size_t u = 0; u <= stringHeader.size(); ++u)
      {
         bool bEnd = (u == stringHeader.size());
         if(bEnd == false)
         {
            char c = stringHeader[u];
            if(is_string_delimiter(c))
            {
               ++u;
               while(u < stringHeader.size() && stringHeader[u] != c) { ++u; }
               continue;
            }
            if(c == '(') { ++iDepth; continue; }
            if(c == ')') { --iDepth; continue; }
         }

         if(bEnd == true || ((stringHeader[u] == ',' || stringHeader[u] == ';') && iDepth == 0))
         {
            if(uCount < 3) { pstringPart[uCount] = stringHeader.substr(uStart, u - uStart); }
            ++uCount;
            uStart = u + 1;
         }
      }
      return uCount;
   }

   /// Split comma-separated argument list at top-level commas (ignores nested parens and string literals).
   inline void split_argument_list_s(std::string_view stringArgument, std::vector<std::string_view>& vectorPart)
   {
      vectorPart.clear();
      size_t uStart = 0;
      int iDepth = 0;

      for(size_t u = 0; u <= stringArgument.size(); ++u)
      {
         bool bEnd = (u == stringArgument.size());
         if(bEnd == false)
         {
            char iCharacter = stringArgument[u];
            if(is_string_delimiter(iCharacter))
            {
               ++u;
               while(u < stringArgument.size() && stringArgument[u] != iCharacter) { ++u; }
               continue;
            }

            if(iCharacter == '(') { ++iDepth; continue; }
            if(iCharacter == ')') { --iDepth; continue; }
         }

         if(bEnd == true || (stringArgument[u] == ',' && iDepth == 0))
         {
            vectorPart.push_back(code::trim_s(stringArgument.substr(uStart, u - uStart)));
            uStart = u + 1;
         }
      }
   }

   /// Parse "name(arg0, arg1, ...)" from function declaration rest or call expression.
   inline bool parse_function_signature_s(std::string_view stringSignature, std::string_view& stringName, std::vector<std::string_view>& vectorArgument, std::string& stringError)
   {
      stringName = {};
      vectorArgument.clear();

      stringSignature = code::trim_s(stringSignature);
      if(stringSignature.empty())
      {
         stringError = "empty function signature";
         return false;
      }

      size_t uOpen = stringSignature.find('(');
      size_t uClose = stringSignature.rfind(')');
      if(uOpen == std::string_view::npos || uClose == std::string_view::npos || uClose < uOpen)
      {
         stringError = "function signature must use name(args)";
         return false;
      }

      if(code::trim_s(stringSignature.substr(uClose + 1)).empty() == false)
      {
         stringError = "unexpected trailing characters after ')'";
         return false;
      }

      stringName = code::trim_s(stringSignature.substr(0, uOpen));
      if(stringName.empty())
      {
         stringError = "missing function name";
         return false;
      }

      if( is_alphabetic(stringName.front()) == false )
      {
         stringError = "invalid function name";
         return false;
      }

      for(char iCharacter : stringName)
      {
         bool bValid = is_identifier(iCharacter);
         if(bValid == false)
         {
            stringError = "invalid function name";
            return false;
         }
      }

      std::string_view stringArgument = code::trim_s(stringSignature.substr(uOpen + 1, uClose - uOpen - 1));
      if( stringArgument.empty() == false)
      {
         split_argument_list_s(stringArgument, vectorArgument);
         for(std::string_view stringItem : vectorArgument)
         {
            if(stringItem.empty())
            {
               stringError = "empty argument in function signature";
               return false;
            }
         }
      }

      return true;
   }

   /// Expand a bare step value (`for i = 1, i < 10, 1`) into postfix `i = i + 1`.
   /// Loop variable is taken from the first token in init, operator names are static so no text is allocated.
   inline void expand_for_step_s(const std::vector<token>& vectorInitialize, std::vector<token>& vectorStep)
   {
      if(vectorStep.size() != 1 || vectorStep[0].get_token_type() != eTokenTypeValue) { return; }
      if(vectorInitialize.empty() == true || vectorInitialize[0].get_token_type() != eTokenTypeVariable) { return; }

      token tokenVariable(eTokenTypeVariable, vectorInitialize[0].get_name());
      token tokenAssign(tokenVariable);
      tokenAssign.set_assign();
      token tokenValue(vectorStep[0]);

      vectorStep.clear();
      vectorStep.push_back(tokenAssign);
      vectorStep.push_back(tokenVariable);
      vectorStep.push_back(tokenValue);
      vectorStep.emplace_back(eTokenTypeOperator, token::operator_s(token::eOperatorAdd));
      vectorStep.emplace_back(eTokenTypeOperator, token::operator_s(token::eOperatorAssign));
   }

   /**
    * @brief Internal block-stack entry used during compilation.
    *
    * One entry is pushed for every `begin` keyword encountered.  When the
    * matching `end` is found the entry is used to backpatch all pending jumps
    * that need to know where the block ends.
    */
   struct block
   {
      enum enumKind : uint8_t
      {
         eKindIf = 0, ///< if / else-if block
         eKindElse = 1, ///< else block
         eKindWhile = 2, ///< while block
         eKindFor = 3, ///< for block
         eKindFunction = 4, ///< function block
      };

      enumKind               m_eKind;

      /// index of the eKindIf / eKindWhile / eKindForCondition statement whose
      /// m_iJump should point past the block
      int32_t                m_iCondIndex = -1;

      /// index of the eKindElseJump statement at the end of an if-body
      /// (needs to be patched to jump past the else-body too)
      int32_t                m_iElseJumpIndex = -1;

      /// for-loop: index of the eKindForCondition statement (continue target)
      int32_t                m_iForCondIndex = -1;

      /// for-loop: index of the eKindForStep statement (loop-back target)
      int32_t                m_iForStepIndex = -1;

      /// function: index of function metadata inside code::m_vectorFunction
      int32_t                m_iFunctionIndex = -1;

      /// function: index of eKindFunctionSkip statement to patch on `end`
      int32_t                m_iFunctionSkipIndex = -1;

      /// loop only: list of eKindBreak statement indices waiting to be patched
      std::vector<int32_t>   m_vectorBreak;

      /// loop only: list of eKindContinue statement indices waiting to be patched
      std::vector<int32_t>   m_vectorContinue;
   };

} // anonymous namespace


// ===========================================================================
// code - static free functions
// ===========================================================================

/**
 * @brief Skip over one string literal, return pointer past closing delimiter.
 *
 * Delegates to `token::read_string_s` which already handles
 * `'...'`, `"..."`, `'''...'''`, and `"""..."""`.
 *
 * This is the ONLY place in the file that knows about string delimiter rules.
 * If you need different string handling, replace this function body.
 */
const char* code::scan_string_end_s(const char* piszBegin, const char* piszEnd)
{
   assert(piszBegin < piszEnd);
   std::string_view string_;
   const char* piszAfter = nullptr;
   token::read_string_s(piszBegin, piszEnd, string_, &piszAfter);
   return piszAfter != nullptr ? piszAfter : piszEnd;
}

/** ------------------------------------------------------------------------- scan_line_end_s
 * @brief Find the end of one logical line in the source text.
 *
 * A line ends at `\n`, `;`, or `piszEnd`.  String literals are stepped over
 * so that a newline inside `'''` or `"""` does not end the line early.
 *
 * @param piszBegin     current scan start
 * @param piszEnd       one past the source buffer
 * @param ppiszLineEnd  (out) pointer to the terminator char (`\n`, `;`, or piszEnd)
 * @return string_view covering the line content, NOT including the terminator
 */
std::string_view code::scan_line_end_s(const char* piszBegin, const char* piszEnd, const char** ppiszLineEnd)
{
   const char* pisz_ = piszBegin;

   while(pisz_ < piszEnd)
   {
      char iChar = *pisz_;

      if(is_newline(iChar) == true) { break; }
      if(is_string_delimiter(iChar) == true) { pisz_ = scan_string_end_s(pisz_, piszEnd); continue; }

      ++pisz_;
   }

   if(ppiszLineEnd != nullptr) { *ppiszLineEnd = pisz_; }

   return std::string_view(piszBegin, static_cast<size_t>(pisz_ - piszBegin));
}

/** ------------------------------------------------------------------------- trim_s
 * @brief Trim leading and trailing ASCII whitespace from a string_view.
 */
std::string_view code::trim_s(std::string_view stringLine)
{
   while(stringLine.empty() == false && is_whitespace(stringLine.front())) stringLine.remove_prefix(1);

   while(stringLine.empty() == false && is_whitespace(stringLine.back())) stringLine.remove_suffix(1);

   return stringLine;
}

/** ------------------------------------------------------------------------- starts_with_keyword_s
 * @brief Return true when `stringLine` starts with `stringKeyword` followed
 *        by whitespace or is exactly equal to it (no trailing characters).
 *
 * Example: starts_with_keyword_s("if x > 0", "if") == true
 *          starts_with_keyword_s("ifdef",    "if") == false
 */
bool code::starts_with_keyword_s(std::string_view stringLine, std::string_view stringKeyword)
{
   if(stringLine.size() < stringKeyword.size()) { return false; }
   if(stringLine.substr(0, stringKeyword.size()) != stringKeyword) { return false; }

   if(stringLine.size() == stringKeyword.size()) { return true; } // exact match

   char cNext = stringLine[stringKeyword.size()];
   return is_whitespace(cNext) || cNext == '(' || cNext == ';';
}

/** ------------------------------------------------------------------------- split_keyword_s
 * @brief Split a line into { leading_keyword, rest }.
 *
 * If the line starts with an alphabetic keyword the keyword and the
 * remainder (trimmed) are returned.  If not, the keyword part is empty
 * and the whole line is in `rest`.
 *
 * Example: "if x > 0" -> { "if", "x > 0" }
 *          "x = 1"    -> { "",   "x = 1" }
 */
std::pair<std::string_view, std::string_view> code::split_keyword_s(std::string_view stringLine)
{
   if(stringLine.empty() || is_identifier_start(stringLine[0]) == false) { return { std::string_view{}, stringLine }; }

   size_t uEnd = 0;
   while(uEnd < stringLine.size())
   {
      char iChar = stringLine[uEnd];
      if(is_identifier(iChar) == false) break;
      uEnd++;
   }

   std::string_view stringKeyword = stringLine.substr(0, uEnd);
   std::string_view stringRest = trim_s(stringLine.substr(uEnd));

   return { stringKeyword, stringRest };
}

/** ------------------------------------------------------------------------- compile_expression_s
 * @brief Compile one expression string into a postfix token vector.
 *
 * Uses `tag_formula_keyword` so keyword operators (and, or, not, …) work
 * inside conditions and assignments, then runs `compile` for the shunting-
 * yard reorder.
 */
std::pair<bool, std::string> code::compile_expression_s(std::string_view stringExpression, std::vector<token>& vectorOut)
{
   std::vector<token> vectorInfix;
   vectorInfix.reserve(stringExpression.size() / 2 + 4);

   auto [bParse, stringParseError] = token::parse_s(stringExpression, vectorInfix, tag_formula{});
   if(bParse == false) { return { false, stringParseError }; }
   if(vectorInfix.empty() == true) { return { true,{} }; }

   vectorOut.reserve(vectorInfix.size());
   auto [bCompile, stringCompileError] = token::compile_s(vectorInfix, vectorOut, tag_postfix{});
   if(bCompile == false) { return { false, stringCompileError }; }

   return { true,{} };
}


/** ------------------------------------------------------------------------- set_source
 * @brief Copy source text into a buffer owned by `code`.
 *
 * Tokens and statements only hold `string_view`s, so the text they point into
 * must live as long as the compiled code.  Copy is done once per compile.
 *
 * @param piszBegin  start of source text
 * @param piszEnd    one past source text
 * @return begin and end pointers into the owned buffer
 */
std::pair<const char*, const char*> code::set_source(const char* piszBegin, const char* piszEnd)
{
   assert(piszBegin <= piszEnd);
   size_t uLength = static_cast<size_t>(piszEnd - piszBegin);
   std::shared_ptr<char[]> pBuffer(new char[uLength + 1]);
   if(uLength > 0) { std::memcpy(pBuffer.get(), piszBegin, uLength); }
   pBuffer[uLength] = '\0';

   m_pSource = std::move(pBuffer);
   m_uSourceLength = uLength;

   return { m_pSource.get(), m_pSource.get() + uLength };
}

/** ------------------------------------------------------------------------- compile
 * @brief Compile source text supplied as a null-terminated C string.
 *
 * @param piszSource null-terminated source text
 * @param runtime_ runtime context
 * @return { true, "" } on success, { false, error-message } on failure
 */
std::pair<bool, std::string> code::compile(const char* piszSource, runtime& runtime_)
{
   assert(piszSource != nullptr);
   if(piszSource == nullptr) { return { false, "[code::compile] null source string" }; }
   return compile(piszSource, piszSource + std::strlen(piszSource), runtime_);
}


namespace {
   enum class enumCodeKeyword : int32_t { eKeywordNone = 0, eKeywordBegin, eKeywordBreak_, eKeywordContinue, eKeywordElse, eKeywordEnd, eKeywordFor, eKeywordFunction, eKeywordIf, eKeywordReturn, eKeywordWhile, };

   constexpr enumCodeKeyword keyword_lookup_s(std::string_view s) noexcept
   {
      if(s.empty()) return enumCodeKeyword::eKeywordNone;
      if(is_keyword_start(s.front()) == false) return enumCodeKeyword::eKeywordNone;
      switch(s.size())
      {
      case 2: return s == "if" ? enumCodeKeyword::eKeywordIf : enumCodeKeyword::eKeywordNone;
      case 3:
         if(s == "end") return   enumCodeKeyword::eKeywordEnd;
         if(s == "for") return enumCodeKeyword::eKeywordFor;
         return enumCodeKeyword::eKeywordNone;
      case 4: return s == "else" ? enumCodeKeyword::eKeywordElse : enumCodeKeyword::eKeywordNone;
      case 5:
         if(s == "begin") return enumCodeKeyword::eKeywordBegin;
         if(s == "break") return enumCodeKeyword::eKeywordBreak_;
         if(s == "while") return enumCodeKeyword::eKeywordWhile;
         return enumCodeKeyword::eKeywordNone;
      case 6: return s == "return" ? enumCodeKeyword::eKeywordReturn : enumCodeKeyword::eKeywordNone;
      case 8:
         if(s == "continue") return enumCodeKeyword::eKeywordContinue;
         if(s == "function") return enumCodeKeyword::eKeywordFunction;
         return enumCodeKeyword::eKeywordNone;
      default: return enumCodeKeyword::eKeywordNone;
      }
   }
}


// ===========================================================================
// code::compile
// ===========================================================================

/** ------------------------------------------------------------------------- compile
 * @brief Compile source text into the flat statement list.
 *
 * The `runtime_` parameter is accepted for future use (e.g. pre-declaring
 * variables) but is not required for correctness.
 *
 * @param piszBegin  start of source text
 * @param piszEnd    one past source text
 * @param runtime_   runtime context
 * @return { true, "" } on success, { false, error-message } on failure
 */
std::pair<bool, std::string> code::compile(const char* piszBegin, const char* piszEnd, runtime& runtime_)
{
   m_vectorStatement.clear();
   m_vectorStatement.reserve(64);
   m_vectorFunction.clear();
   std::tie(piszBegin, piszEnd) = set_source(piszBegin, piszEnd);

   struct pending_function_call
   {
      int32_t          m_iStatementIndex = -1;
      std::string_view m_stringFunction;
   };

   std::vector<pending_function_call> vectorPendingFunctionCall;

   // ## Block stack: one entry per open `begin` we have not yet seen `end` for
   std::vector<block> vectorBlock;
   vectorBlock.reserve(4);

   // Tracks an if-condition that was just closed by `end` so an immediate
   // following `else` can still bind to it (`if ... begin ... end else ...`).
   int32_t iPendingIfConditionIndex = -1;

   const char* piszPosition = piszBegin;

   int32_t iLine = 0; ///< line counter for error messages

   while(piszPosition < piszEnd)
   {
      // ### Skip blank / whitespace-only lines and move past terminator ------

      while(piszPosition < piszEnd && is_whitespace(*piszPosition)) { ++piszPosition; } // skip leading horizontal whitespace on a line

      if(piszPosition >= piszEnd) { break; }

      // blank line / comment line starting with #
      if(*piszPosition == '\n') { ++piszPosition; ++iLine; continue; }
      if(*piszPosition == ';') { ++piszPosition; continue; }

      // ### Read one logical line -------------------------------------------

      const char* piszLineEnd = nullptr;
      std::string_view stringLine = scan_line_end_s(piszPosition, piszEnd, &piszLineEnd);
      std::string_view stringTrimmed = trim_s(stringLine);

      // advance past terminator for next iteration
      piszPosition = piszLineEnd;
      if(piszPosition < piszEnd && (*piszPosition == '\n' || *piszPosition == ';'))
      {
         if(*piszPosition == '\n') { ++iLine; }
         piszPosition++;
      }

      if(stringTrimmed.empty()) { continue; }

      // ### Classify the line by its leading keyword ------------------------

      auto [stringKeyword, stringRest] = split_keyword_s(stringTrimmed);

      //const char iFirstChar = stringKeyword.empty() == false ? stringKeyword.front() : '\0';

      auto eKeyword = keyword_lookup_s(stringKeyword);

      // A closed if can only be extended by an immediate `else`.
      if(stringKeyword != "else" && iPendingIfConditionIndex >= 0)
      {
         iPendingIfConditionIndex = -1;
      }

      switch(eKeyword)
      {
         // ---- function --------------------------------------------------------
         case enumCodeKeyword::eKeywordFunction:
         {
            std::string_view stringFunctionName;
            std::vector<std::string_view> vectorParameter;
            std::string stringError;
            if(parse_function_signature_s(stringRest, stringFunctionName, vectorParameter, stringError) == false)
            {
               return { false, "[code::compile_s] function declaration error at line " + std::to_string(iLine) + ": " + stringError };
            }

            auto is_valid_name_ = [](std::string_view stringName) -> bool
               {
                  if(stringName.empty()) return false;
                  char iFirst = stringName.front();
                  bool bValidFirst = is_identifier_start(iFirst);
                  if(bValidFirst == false) return false;
                  for(char iCharacter : stringName)
                  {
                     bool bValid = is_identifier(iCharacter);
                     if(bValid == false) return false;
                  }
                  return true;
               };

            for(std::string_view stringParameter : vectorParameter)
            {
               if(is_valid_name_(stringParameter) == false)
               {
                  return { false, "[code::compile_s] invalid function parameter at line " + std::to_string(iLine) };
               }
            }

            for(const auto& function_ : m_vectorFunction)
            {
               if(function_.m_stringName == stringFunctionName)
               {
                  return { false, "[code::compile_s] duplicate function name '" + std::string(stringFunctionName) + "' at line " + std::to_string(iLine) };
               }
            }

            int32_t iFunctionSkipIndex = static_cast<int32_t>(m_vectorStatement.size());
            m_vectorStatement.emplace_back(statement::eKindFunctionSkip);

            code::script_function function_;
            function_.m_stringName = stringFunctionName;
            function_.m_iEntryIndex = static_cast<int32_t>(m_vectorStatement.size());
            function_.m_vectorParameter = std::move(vectorParameter);
            m_vectorFunction.push_back(std::move(function_));

            block blockFrame;
            blockFrame.m_eKind = block::eKindFunction;
            blockFrame.m_iFunctionIndex = static_cast<int32_t>(m_vectorFunction.size() - 1);
            blockFrame.m_iFunctionSkipIndex = iFunctionSkipIndex;
            vectorBlock.push_back(std::move(blockFrame));
            continue;
         }

         // ---- begin -----------------------------------------------------------
         case enumCodeKeyword::eKeywordBegin:
         {
            // A `begin` without a preceding control-flow keyword is only allowed
            // at top level as a no-op block (rare, but not an error).
            // The block stack was already extended by the preceding if/while/for
            // handler, so `begin` just needs to confirm that the topmost frame
            // has been started.
            if(vectorBlock.empty())
            {
               // bare begin / end block — push a dummy frame so `end` pops it
               block blockFrame;
               blockFrame.m_eKind = block::eKindIf; // reuse if-kind as "bare"
               blockFrame.m_iCondIndex = -1;
               vectorBlock.push_back(std::move(blockFrame));
            }
            // else: frame was already pushed by if / while / for handler
            continue;
         }

         // ---- end -------------------------------------------------------------
         case enumCodeKeyword::eKeywordEnd:
         {
            if(vectorBlock.empty())
            {
               return { false, "[code::compile_s] unexpected 'end' without matching 'begin' at line " + std::to_string(iLine) };
            }

            block blockFrame = std::move(vectorBlock.back());
            vectorBlock.pop_back();

            int32_t iHere = static_cast<int32_t>(m_vectorStatement.size());

            switch(blockFrame.m_eKind)
            {
            case block::eKindIf:
            {
               // Default patch when there is no following else.
               if(blockFrame.m_iCondIndex >= 0) { m_vectorStatement[blockFrame.m_iCondIndex].set_jump(iHere); }

               // Patch any preceding ElseJump to also land HERE.
               if(blockFrame.m_iElseJumpIndex >= 0) { m_vectorStatement[blockFrame.m_iElseJumpIndex].set_jump(iHere); }

               // Allow immediate `else` after `end` to rebind the false branch.
               iPendingIfConditionIndex = blockFrame.m_iCondIndex;
               break;
            }

            case block::eKindElse:
            {
               // Patch the ElseJump (emitted at end of if-body) to land HERE
               if(blockFrame.m_iElseJumpIndex >= 0) { m_vectorStatement[blockFrame.m_iElseJumpIndex].set_jump(iHere); }
               break;
            }

            case block::eKindWhile:
            {
               // Emit the loop-back jump to the while condition
               statement stmtLoopBack_(statement::eKindLoopBack, blockFrame.m_iCondIndex);
               m_vectorStatement.push_back(std::move(stmtLoopBack_));
               iHere = static_cast<int32_t>(m_vectorStatement.size()); // re-compute after push

               // Patch while condition to jump past loop-back
               if(blockFrame.m_iCondIndex >= 0) { m_vectorStatement[blockFrame.m_iCondIndex].set_jump(iHere); }

               // Patch break statements
               for(int32_t iBreak : blockFrame.m_vectorBreak) { m_vectorStatement[iBreak].set_jump(iHere); }

               // Patch continue statements -> jump to while condition
               for(int32_t iCont : blockFrame.m_vectorContinue) { m_vectorStatement[iCont].set_jump(blockFrame.m_iCondIndex); }

               break;
            }

            case block::eKindFor:
            {
               // Emit step statement looping back to condition
               // The step tokens are already compiled inside the for-step statement.
               // We just need a LoopBack pointing at eKindForCondition.
               statement statementLoopBack(statement::eKindLoopBack, blockFrame.m_iForStepIndex);
               m_vectorStatement.push_back(std::move(statementLoopBack));
               iHere = static_cast<int32_t>(m_vectorStatement.size());

               // Patch ForCond to exit past loop-back
               if(blockFrame.m_iForCondIndex >= 0)
                  m_vectorStatement[blockFrame.m_iForCondIndex].set_jump(iHere);

               // Patch break -> past loop
               for(int32_t iBreak : blockFrame.m_vectorBreak)
                  m_vectorStatement[iBreak].set_jump(iHere);

               // Patch continue -> step statement
               for(int32_t iCont : blockFrame.m_vectorContinue)
                  m_vectorStatement[iCont].set_jump(blockFrame.m_iForStepIndex);

               break;
            }

            case block::eKindFunction:
            {
               // Ensure function has an implicit return at block end.
               m_vectorStatement.emplace_back(statement::eKindReturn);
               iHere = static_cast<int32_t>(m_vectorStatement.size());

               if(blockFrame.m_iFunctionSkipIndex >= 0)
               {
                  m_vectorStatement[blockFrame.m_iFunctionSkipIndex].set_jump(iHere);
               }

               if(blockFrame.m_iFunctionIndex >= 0)
               {
                  m_vectorFunction[blockFrame.m_iFunctionIndex].m_iExitIndex = iHere;
               }
               break;
            }
            } // switch frame kind

            continue;
         }

         // ---- else ------------------------------------------------------------
         case enumCodeKeyword::eKeywordElse:
         {
            // `else` directly after an open if-body (`if ... else ...`).
            if(vectorBlock.empty() == false && vectorBlock.back().m_eKind == block::eKindIf)
            {
               // End the if-body: emit an unconditional jump that will be patched
               // to skip the else-body once we see its `end`.
               int32_t iElseJumpIndex = static_cast<int32_t>(m_vectorStatement.size());
               m_vectorStatement.emplace_back(statement::eKindElseJump);

               int32_t iElseBodyStart = static_cast<int32_t>(m_vectorStatement.size());

               // Patch the if-condition jump to land at the else-body start
               block& frame_ = vectorBlock.back();
               if(frame_.m_iCondIndex >= 0)
                  m_vectorStatement[frame_.m_iCondIndex].set_jump(iElseBodyStart);

               // Convert the if-frame to an else-frame and record the jump index
               frame_.m_eKind = block::eKindElse;
               frame_.m_iCondIndex = -1;
               frame_.m_iElseJumpIndex = iElseJumpIndex;

               iPendingIfConditionIndex = -1;
               continue;
            }

            // `else` after a closed if-body (`if ... begin ... end else ...`).
            if(iPendingIfConditionIndex >= 0)
            {
               int32_t iElseJumpIndex = static_cast<int32_t>(m_vectorStatement.size());
               m_vectorStatement.emplace_back(statement::eKindElseJump);

               int32_t iElseBodyStart = static_cast<int32_t>(m_vectorStatement.size());
               m_vectorStatement[iPendingIfConditionIndex].set_jump(iElseBodyStart);
               iPendingIfConditionIndex = -1;

               block frame_;
               frame_.m_eKind = block::eKindElse;
               frame_.m_iElseJumpIndex = iElseJumpIndex;
               vectorBlock.push_back(std::move(frame_));
               continue;
            }

            return { false, "[code::compile_s] 'else' without matching 'if' at line " + std::to_string(iLine) };
         }

         // ---- if --------------------------------------------------------------
         case enumCodeKeyword::eKeywordIf:
         {
            if(stringRest.empty())
            {
               return { false, "[code::compile_s] 'if' without condition at line " + std::to_string(iLine) };
            }

            // Compile condition expression
            std::vector<token> vectorCond;
            auto [bOk, stringError] = compile_expression_s(stringRest, vectorCond);
            if(bOk == false) { return { false, stringError }; }

            int32_t iCondIndex = static_cast<int32_t>(m_vectorStatement.size());
            statement stmtIf_(statement::eKindIf, std::move(vectorCond));
            stmtIf_.m_stringSource = stringTrimmed;
            m_vectorStatement.push_back(std::move(stmtIf_));

            // Push a block frame; `begin` on the next line will confirm it,
            // `end` will close and patch it.
            block frame_;
            frame_.m_eKind = block::eKindIf;
            frame_.m_iCondIndex = iCondIndex;
            vectorBlock.push_back(std::move(frame_));
            continue;
         }

         // ---- while -----------------------------------------------------------
         case enumCodeKeyword::eKeywordWhile:
         {
            if(stringRest.empty()) { return { false, "[code::compile_s] 'while' without condition at line " + std::to_string(iLine) }; }

            // Compile condition
            std::vector<token> vectorCond;
            auto [bOk, stringError] = compile_expression_s(stringRest, vectorCond);
            if(bOk == false) { return { false, stringError }; }

            int32_t iCondIndex = static_cast<int32_t>(m_vectorStatement.size());
            statement stmtWhile_(statement::eKindWhile, std::move(vectorCond));
            stmtWhile_.m_stringSource = stringTrimmed;
            m_vectorStatement.push_back(std::move(stmtWhile_));

            block frame_;
            frame_.m_eKind = block::eKindWhile;
            frame_.m_iCondIndex = iCondIndex;
            vectorBlock.push_back(std::move(frame_));
            continue;
         }

         // ---- for -------------------------------------------------------------
         // Syntax:  for <init>, <condition>, <step>
         // Example: for i = 0, i < 10, i = i + 1
         case enumCodeKeyword::eKeywordFor:
         {
            if(stringRest.empty())
            {
               return { false, "[code::compile_s] 'for' without arguments at line " + std::to_string(iLine) };
            }

            statement stmtFor(statement::eKindForInit);
            stmtFor.m_stringSource = stringRest;


            // Split "init, condition, step" at top-level commas (Lua style, each part is an expression)
            std::string_view piPart_[3];
            if(split_for_header_s(stringRest, piPart_) != 3) return { false, "[code::compile_s] 'for' needs 'init, condition, step' at line " + std::to_string(iLine) };

            std::string_view stringStart = trim_s(piPart_[0]);
            std::string_view stringLimit = trim_s(piPart_[1]);
            std::string_view stringStep = trim_s(piPart_[2]);

            if(stringStart.empty()) return { false, "[code::compile_s] 'for' empty init expression at line " + std::to_string(iLine) };
            if(stringLimit.empty()) return { false, "[code::compile_s] 'for' empty condition expression at line " + std::to_string(iLine) };
            if(stringStep.empty()) return { false, "[code::compile_s] 'for' empty step expression at line " + std::to_string(iLine) };

            // -- ForInit: init expression, for example i = 1
            {
               std::vector<token> vectorInitialize;
               auto [bOk, stringError] = compile_expression_s(stringStart, vectorInitialize);
               if(bOk == false) { return { false, stringError }; }

               // ## if last character in vectorInitialize is equal, change to assaign
               if(vectorInitialize.empty() == false)
               {
                  token& tokenLast = vectorInitialize.back();
                  if(tokenLast.is_equal() == true) { tokenLast.set_assign(); }   // convert `=` to assignment operator
               }

               stmtFor = std::move(vectorInitialize);

               m_vectorStatement.push_back(std::move(stmtFor));
            }

            // -- ForCond: condition expression, for example i < 10
            int32_t iForCondIndex = static_cast<int32_t>(m_vectorStatement.size());
            {
               std::vector<token> vectorCond;
               auto [bOk, stringError] = compile_expression_s(stringLimit, vectorCond);
               if(bOk == false) { return { false, stringError }; }

               statement stmtCond_(statement::eKindForCondition, std::move(vectorCond));
               m_vectorStatement.push_back(std::move(stmtCond_));
            }

            // Layout:
            //   [ForCond]   condition  -> past loop when false
            //   [ForSkip]   ElseJump   -> body start  (skips step on first entry)
            //   [ForStep]   step expr  -> ForCond
            //   [body...]
            //   [LoopBack]             -> ForStep
            //   [past loop]
            int32_t iForStepIndex = static_cast<int32_t>(m_vectorStatement.size()) + 1;

            statement stmtSkip_(statement::eKindElseJump);
            stmtSkip_.m_iJump = iForStepIndex + 1;
            m_vectorStatement.push_back(std::move(stmtSkip_));

            // -- ForStep: step expression, for example i = i + 1
            {
               std::vector<token> vectorStep;
               auto [bOk, stringError] = compile_expression_s(stringStep, vectorStep);
               if(bOk == false) { return { false, stringError }; }
               expand_for_step_s(m_vectorStatement[iForCondIndex - 1].m_vectorToken, vectorStep);

               statement stmtStep_(statement::eKindForStep, std::move(vectorStep));
               stmtStep_.m_iJump = iForCondIndex;
               m_vectorStatement.push_back(std::move(stmtStep_));
            }                                                                     assert(static_cast<int32_t>(m_vectorStatement.size()) - 1 == iForStepIndex);

            block frame_;
            frame_.m_eKind = block::eKindFor;
            frame_.m_iForCondIndex = iForCondIndex;
            frame_.m_iForStepIndex = iForStepIndex;

            vectorBlock.push_back(std::move(frame_));
            continue;
         }

         // ---- break -----------------------------------------------------------
         case enumCodeKeyword::eKeywordBreak_:
         {
            // Find innermost loop frame
            bool bFoundLoop = false;
            for(int32_t i = static_cast<int32_t>(vectorBlock.size()) - 1; i >= 0; --i)
            {
               if(vectorBlock[i].m_eKind == block::eKindWhile ||
                  vectorBlock[i].m_eKind == block::eKindFor)
               {
                  int32_t iBreakIdx = static_cast<int32_t>(m_vectorStatement.size());
                  m_vectorStatement.emplace_back(statement::eKindBreak);
                  vectorBlock[i].m_vectorBreak.push_back(iBreakIdx);
                  bFoundLoop = true;
                  break;
               }
            }

            if(bFoundLoop == false)
               return { false, "[code::compile_s] 'break' outside loop at line " + std::to_string(iLine) };

            continue;
         }

         // ---- continue --------------------------------------------------------
         case enumCodeKeyword::eKeywordContinue:
         {
            bool bFoundLoop = false;
            for(int32_t i = static_cast<int32_t>(vectorBlock.size()) - 1; i >= 0; --i)
            {
               if(vectorBlock[i].m_eKind == block::eKindWhile ||
                  vectorBlock[i].m_eKind == block::eKindFor)
               {
                  int32_t iContinueIndex = static_cast<int32_t>(m_vectorStatement.size());
                  m_vectorStatement.emplace_back(statement::eKindContinue);
                  vectorBlock[i].m_vectorContinue.push_back(iContinueIndex);
                  bFoundLoop = true;
                  break;
               }
            }

            if(bFoundLoop == false) { return { false, "[code::compile_s] 'continue' outside loop at line " + std::to_string(iLine) }; }

            continue;
         }

         // ---- return ----------------------------------------------------------
         case enumCodeKeyword::eKeywordReturn:
         {
            if(stringRest.empty() == false)
            {
               return { false, "[code::compile_s] return value is not supported at line " + std::to_string(iLine) };
            }

            bool bInsideFunction = false;
            for(int32_t i = static_cast<int32_t>(vectorBlock.size()) - 1; i >= 0; --i)
            {
               if(vectorBlock[i].m_eKind == block::eKindFunction)
               {
                  bInsideFunction = true;
                  break;
               }
            }

            if(bInsideFunction == false)
            {
               return { false, "[code::compile_s] 'return' outside function at line " + std::to_string(iLine) };
            }

            statement statementReturn(statement::eKindReturn);
            statementReturn.m_stringSource = stringTrimmed;
            m_vectorStatement.push_back(std::move(statementReturn));
            continue;
         }
         default:
            break;
      }

      // ---- function call
      if(stringKeyword.empty() == false && stringRest.empty() == false && stringRest.front() == '(')
      {
         std::string_view stringFunctionName;
         std::vector<std::string_view> vectorArgumentExpression;
         std::string stringError;
         if(parse_function_signature_s(stringTrimmed, stringFunctionName, vectorArgumentExpression, stringError))
         {
            statement statementCall(statement::eKindFunctionCall);
            statementCall.m_stringSource = stringTrimmed;
            statementCall.m_vectorArgumentToken.reserve(vectorArgumentExpression.size());

            for(std::string_view stringExpression : vectorArgumentExpression)
            {
               std::vector<token> vectorArgument;
               auto [bOk, stringCompileError] = compile_expression_s(stringExpression, vectorArgument);
               if(bOk == false)
               {
                  return { false, "[code::compile_s] function call argument error at line " + std::to_string(iLine) + ": " + stringCompileError };
               }
               statementCall.m_vectorArgumentToken.push_back(std::move(vectorArgument));
            }

            int32_t iStatementIndex = static_cast<int32_t>(m_vectorStatement.size());
            m_vectorStatement.push_back(std::move(statementCall));

            pending_function_call pendingCall_;
            pendingCall_.m_iStatementIndex = iStatementIndex;
            pendingCall_.m_stringFunction = stringFunctionName;
            vectorPendingFunctionCall.push_back(std::move(pendingCall_));
            continue;
         }
      }

      // ---- plain expression -----------------------------------------------
      {
         std::vector<token> vectorPostfix;
         auto [bOk, stringError] = compile_expression_s(stringTrimmed, vectorPostfix);
         if(bOk == false)
            return { false, "[code::compile_s] expression error at line " + std::to_string(iLine) + ": " + stringError };

         if(vectorPostfix.empty() == false)
         {
            statement stmtExpr_(statement::eKindExpression, std::move(vectorPostfix));
            stmtExpr_.m_stringSource = stringTrimmed;
            m_vectorStatement.push_back(std::move(stmtExpr_));
         }
      }

   } // while source not exhausted

   // ## Check for unclosed blocks
   if(vectorBlock.empty() == false)
   {
      return { false, "[code::compile_s] " + std::to_string(vectorBlock.size()) + " unclosed 'begin' block(s)" };
   }

   // Resolve all function calls to direct jump targets once (fast at execute-time).
   for(const auto& pendingCall_ : vectorPendingFunctionCall)
   {
      int32_t iFunctionIndex = -1;
      for(size_t u = 0; u < m_vectorFunction.size(); ++u)
      {
         if(m_vectorFunction[u].m_stringName == pendingCall_.m_stringFunction)
         {
            iFunctionIndex = static_cast<int32_t>(u);
            break;
         }
      }

      if(iFunctionIndex < 0)
      {
         return { false, "[code::compile_s] unknown function '" + std::string(pendingCall_.m_stringFunction) + "'" };
      }

      statement& statementCall = m_vectorStatement[pendingCall_.m_iStatementIndex];
      statementCall.m_iJump = iFunctionIndex;
   }

   return { true,{} };
}


// ===========================================================================
// code::compile_lua
// ===========================================================================

/** -------------------------------------------------------------------------- lua_translate_operators_s
 * @brief Replace Lua-specific operator spellings with expression-engine equivalents.
 *
 * The only substitution currently needed is `~=` (Lua not-equal) -> `!=`.
 * String literals inside the expression are skipped so their content is never
 * modified.
 *
 * @param stringExpression  raw Lua expression text
 * @return                  expression with Lua operators replaced
 */
std::string code::lua_translate_operators_s(std::string_view stringExpression)
{
   std::string stringResult;
   stringResult.reserve(stringExpression.size());

   const char* pisz_ = stringExpression.data();
   const char* piszEnd_ = pisz_ + stringExpression.size();

   while(pisz_ < piszEnd_)
   {
      char iCharacter = *pisz_;

      // ## skip string literals verbatim so we never alter their content
      if(is_string_delimiter(iCharacter))
      {
         const char* piszAfter = scan_string_end_s(pisz_, piszEnd_);
         stringResult.append(pisz_, static_cast<size_t>(piszAfter - pisz_));
         pisz_ = piszAfter;
         continue;
      }

      // ## translate ~= to !=
      if(iCharacter == '~' && (pisz_ + 1) < piszEnd_ && pisz_[1] == '=')
      {
         stringResult += "!=";
         pisz_ += 2;
         continue;
      }

      stringResult += iCharacter;
      ++pisz_;
   }

   return stringResult;
}


/** -------------------------------------------------------------------------- compile_lua
 * @brief Compile Lua-syntax source into the flat statement list.
 *
 * ### Lua syntax handled
 *
 * ```lua
 * if condition then
 *     -- body
 * elseif condition then
 *     -- body
 * else
 *     -- body
 * end
 *
 * while condition do
 *     -- body
 * end
 *
 * repeat
 *     -- body
 * until condition
 *
 * for i = first, last [, delta] do
 *     -- body
 * end
 *
 * break
 * ```
 *
 * ### Block delimiters
 *
 * | `compile`  | `compile_lua` |
 * |------------|---------------|
 * | `begin`    | `then` / `do` |
 * | `end`      | `end`         |
 *
 * `then` and `do` close the control-flow header line and open the body —
 * they may appear at the end of the same line as the keyword:
 * `if x > 0 then` is one logical line, not two.
 *
 * ### repeat / until
 *
 * Compiled as: body statements, then an inverted-condition `eKindIf` that
 * jumps PAST the loop when the `until` condition is TRUE (loop exits when
 * condition becomes true), followed by an `eKindLoopBack` to the first body
 * statement.
 *
 * Layout:
 * ```
 * [B]   <body statements>
 * [U]   eKindIf(until_cond)  -> [U+2]  (exits when condition TRUE)
 * [U+1] eKindLoopBack        -> [B]
 * [U+2] (past loop)
 * ```
 *
 * @param piszBegin  start of Lua source text
 * @param piszEnd    one past end of source text
 * @param runtime_   runtime context
 * @return { true, "" } on success, { false, error-message } on failure
 */
std::pair<bool, std::string> code::compile_lua(const char* piszBegin, const char* piszEnd, runtime& runtime_)
{
   m_vectorStatement.clear();
   std::tie(piszBegin, piszEnd) = set_source(piszBegin, piszEnd);

   std::vector<block> vectorBlock; ///< stack of open blocks (if/elseif/else, while, repeat, for)
   vectorBlock.reserve(4);

   const char* piszPosition = piszBegin;
   int32_t iLine = 0;                                                         ///< line counter for error messages

   while(piszPosition < piszEnd)
   {
      // ### Skip leading horizontal whitespace on a line --------------------

      while(piszPosition < piszEnd && is_whitespace(*piszPosition)) { ++piszPosition; }

      if(piszPosition >= piszEnd) { break; }

      // blank line
      if(is_newline(*piszPosition))
      {
         if(*piszPosition == '\n') { ++iLine; }
         ++piszPosition;
         continue;
      }

      // ### Read one logical line -------------------------------------------

      const char* piszLineEnd = nullptr;
      std::string_view stringLine = scan_line_end_s(piszPosition, piszEnd, &piszLineEnd);
      std::string_view stringTrimmed = trim_s(stringLine);

      // advance past terminator
      piszPosition = piszLineEnd;
      if(piszPosition < piszEnd && *piszPosition == '\n') { ++iLine; ++piszPosition; }

      if(stringTrimmed.empty()) { continue; }

      // ### Split into leading keyword and remainder -------------------------

      auto [stringKeyword, stringRest] = split_keyword_s(stringTrimmed);      // @TODO: Optimise: speed upp checks for keywords

      // ---- end -------------------------------------------------------------
      // Closes: if/elseif/else chain, while, repeat, for
      if(stringKeyword == "end")
      {
         if(vectorBlock.empty()) { return { false, "[code::compile_lua] unexpected 'end' at line " + std::to_string(iLine) }; }

         block frameBlock = std::move(vectorBlock.back());
         vectorBlock.pop_back();

         int32_t iHere = static_cast<int32_t>(m_vectorStatement.size());

         switch(frameBlock.m_eKind)
         {
         case block::eKindIf:
         {
            // Patch the last condition (if or elseif) to jump HERE
            if(frameBlock.m_iCondIndex >= 0) { m_vectorStatement[frameBlock.m_iCondIndex].set_jump(iHere); }

            // Patch the most-recent else-jump to land HERE
            if(frameBlock.m_iElseJumpIndex >= 0) { m_vectorStatement[frameBlock.m_iElseJumpIndex].set_jump(iHere); }

            // Patch any earlier elseif-chain else-jumps (stored in m_vectorBreak)
            // @NOTE m_vectorBreak is reused for ElseJump chain indices in compile_lua
            for(int32_t iElseJump : frameBlock.m_vectorBreak) { m_vectorStatement[iElseJump].set_jump(iHere); }

            break;
         }

         case block::eKindElse:
         {
            // Patch the else-body jump to land HERE
            if(frameBlock.m_iElseJumpIndex >= 0) { m_vectorStatement[frameBlock.m_iElseJumpIndex].set_jump(iHere); }

            // Patch earlier elseif-chain jumps (also stored in m_vectorBreak)
            for(int32_t iElseJump : frameBlock.m_vectorBreak) { m_vectorStatement[iElseJump].set_jump(iHere); }

            break;
         }

         case block::eKindWhile:
         {
            // Emit loop-back to while condition
            statement stmtLoopBack_(statement::eKindLoopBack, frameBlock.m_iCondIndex);
            m_vectorStatement.push_back(std::move(stmtLoopBack_));
            iHere = static_cast<int32_t>(m_vectorStatement.size());

            // Patch while condition to jump past loop
            if(frameBlock.m_iCondIndex >= 0) { m_vectorStatement[frameBlock.m_iCondIndex].set_jump(iHere); }

            for(int32_t iBreak : frameBlock.m_vectorBreak) { m_vectorStatement[iBreak].set_jump(iHere); }

            for(int32_t iContinue : frameBlock.m_vectorContinue) { m_vectorStatement[iContinue].set_jump(frameBlock.m_iCondIndex); }

            break;
         }

         case block::eKindFor:
         {
            // Emit loop-back to ForStep (which then jumps to ForCond)
            statement stmtLoopBack_(statement::eKindLoopBack, frameBlock.m_iForStepIndex);
            m_vectorStatement.push_back(std::move(stmtLoopBack_));
            iHere = static_cast<int32_t>(m_vectorStatement.size());

            // Patch ForCond false-exit to land HERE
            if(frameBlock.m_iForCondIndex >= 0)
               m_vectorStatement[frameBlock.m_iForCondIndex].set_jump(iHere);

            for(int32_t iBreak : frameBlock.m_vectorBreak)
               m_vectorStatement[iBreak].set_jump(iHere);

            for(int32_t iContinue : frameBlock.m_vectorContinue)
               m_vectorStatement[iContinue].set_jump(frameBlock.m_iForStepIndex);

            break;
         }

         case block::eKindFunction: { return { false, "[code::compile_lua] function blocks are only supported in compile() mode" }; }
         } // switch frame kind
         continue;
      }

      // ---- if --------------------------------------------------------------
      // Syntax: if <condition> then
      if(stringKeyword == "if")
      {
         if(stringRest.empty()) { return { false, "[code::compile_lua] 'if' without condition at line " + std::to_string(iLine) }; }

         // Strip trailing 'then' keyword — it may appear at end of condition
         std::string_view stringCondition = stringRest;
         {
            auto [stringLastKeyword, stringAfterLast] = split_keyword_s(stringCondition);
            // walk to last token: find 'then' at the tail
            // Simple approach: if the last word is 'then', remove it
            if(stringCondition.size() >= 4)
            {
               std::string_view stringTail = trim_s(stringCondition.substr(stringCondition.rfind(' ') == std::string_view::npos ? 0 : stringCondition.rfind(' ')));
               if(stringTail == "then")
               {
                  size_t uThenPos = stringCondition.rfind("then");
                  stringCondition = trim_s(stringCondition.substr(0, uThenPos));
               }
            }
         }

         // std::string stringTranslated = lua_translate_operators_s(stringCondition); // @TODO: For later, now use C++ operator
         std::vector<token> vectorCondition;
         auto [bOk, stringError] = compile_expression_s(stringCondition, vectorCondition);
         if(bOk == false) { return { false, stringError }; }

         int32_t iCondIndex = static_cast<int32_t>(m_vectorStatement.size());
         statement stmtIf_(statement::eKindIf, std::move(vectorCondition));
         stmtIf_.m_stringSource = stringTrimmed;
         m_vectorStatement.push_back(std::move(stmtIf_));

         block frame_;
         frame_.m_eKind = block::eKindIf;
         frame_.m_iCondIndex = iCondIndex;
         vectorBlock.push_back(std::move(frame_));
         continue;
      }

      // ---- elseif ----------------------------------------------------------
      // Syntax: elseif <condition> then
      // Closes the previous if/elseif body and opens a new condition branch.
      if(stringKeyword == "elseif")
      {
         if(vectorBlock.empty() || vectorBlock.back().m_eKind != block::eKindIf)
         {
            return { false, "[code::compile_lua] 'elseif' without matching 'if' at line " + std::to_string(iLine) };
         }
         if(stringRest.empty())
         {
            return { false, "[code::compile_lua] 'elseif' without condition at line " + std::to_string(iLine) };
         }

         // ## End the current if/elseif body with an unconditional jump.
         // This jump will be chained into a list so all branches skip past the
         // entire if/elseif/else/end block.  We store it in m_iElseJumpIndex
         // by linking: the new ElseJump's jump will be patched at the NEXT
         // elseif / else / end.  To support a chain of elseif branches we
         // keep a vector of pending ElseJump indices in the block frame.
         // Because block only stores one m_iElseJumpIndex we emit a new jump,
         // patch the previous condition's false-branch to land at the new
         // elseif condition, then record the new jump index.

         int32_t iElseJumpIndex = static_cast<int32_t>(m_vectorStatement.size());
         m_vectorStatement.emplace_back(statement::eKindElseJump); // will be patched at end

         int32_t iNewCondStart = static_cast<int32_t>(m_vectorStatement.size());

         // Patch the PREVIOUS condition's false-jump to land here (at the new elseif condition)
         block& frame_ = vectorBlock.back();
         if(frame_.m_iCondIndex >= 0)
            m_vectorStatement[frame_.m_iCondIndex].set_jump(iNewCondStart);

         // The previous ElseJump still needs patching; collect it alongside any earlier ones.
         // We reuse m_vectorBreak to store pending ElseJump indices (they will all be
         // patched to the same final destination at `end`).
         if(frame_.m_iElseJumpIndex >= 0)
            frame_.m_vectorBreak.push_back(frame_.m_iElseJumpIndex); // @NOTE reusing m_vectorBreak for ElseJump chain

         frame_.m_iElseJumpIndex = iElseJumpIndex;

         // ## Compile the elseif condition
         std::string_view stringCondition = stringRest;
         {
            size_t uThenPos = stringCondition.rfind("then");
            if(uThenPos != std::string_view::npos)
               stringCondition = trim_s(stringCondition.substr(0, uThenPos));
         }

         //std::string stringTranslated = lua_translate_operators_s( stringCondition ); // @TODO: For later, now use C++ operator
         std::vector<token> vectorCondition;
         vectorCondition.reserve(16);
         auto [bOk, stringError] = compile_expression_s(stringCondition, vectorCondition);
         if(bOk == false) { return { false, stringError }; }

         int32_t iCondIndex = static_cast<int32_t>(m_vectorStatement.size());
         statement stmtElseIf_(statement::eKindIf, std::move(vectorCondition));
         stmtElseIf_.m_stringSource = stringTrimmed;
         m_vectorStatement.push_back(std::move(stmtElseIf_));

         frame_.m_iCondIndex = iCondIndex; // frame stays on stack, condition index updated
         continue;
      }

      // ---- else ------------------------------------------------------------
      if(stringKeyword == "else")
      {
         if(vectorBlock.empty() || vectorBlock.back().m_eKind != block::eKindIf)  { return { false, "[code::compile_lua] 'else' without matching 'if' at line " + std::to_string(iLine) }; }

         // Emit the end-of-if-body unconditional jump
         int32_t iElseJumpIndex = static_cast<int32_t>(m_vectorStatement.size());
         m_vectorStatement.emplace_back(statement::eKindElseJump);

         int32_t iElseBodyStart = static_cast<int32_t>(m_vectorStatement.size());

         block& frameBlock = vectorBlock.back();

         // Patch the last condition's false-jump to land at else-body start
         if(frameBlock.m_iCondIndex >= 0)
            m_vectorStatement[frameBlock.m_iCondIndex].set_jump(iElseBodyStart);

         // Collect any pending ElseJumps from elseif chain into the frame's break list
         if(frameBlock.m_iElseJumpIndex >= 0) { frameBlock.m_vectorBreak.push_back(frameBlock.m_iElseJumpIndex); }

         frameBlock.m_eKind = block::eKindElse;
         frameBlock.m_iCondIndex = -1;
         frameBlock.m_iElseJumpIndex = iElseJumpIndex; // this one gets patched at `end`
         continue;
      }

      // ---- while -----------------------------------------------------------
      // Syntax: while <condition> do
      if(stringKeyword == "while")
      {
         if(stringRest.empty()) { return { false, "[code::compile_lua] 'while' without condition at line " + std::to_string(iLine) }; }

         // Strip trailing 'do'
         std::string_view stringCondition = stringRest;
         {
            size_t uDoPos = stringCondition.rfind("do");
            if(uDoPos != std::string_view::npos)
            {
               // only strip if it is a standalone word
               bool bWordBoundaryBefore = (uDoPos == 0 || is_whitespace(stringCondition[uDoPos - 1]));
               bool bWordBoundaryAfter = ((uDoPos + 2) >= stringCondition.size() || is_whitespace(stringCondition[uDoPos + 2]));
               if(bWordBoundaryBefore && bWordBoundaryAfter)
                  stringCondition = trim_s(stringCondition.substr(0, uDoPos));
            }
         }

         // std::string stringTranslated = lua_translate_operators_s(stringCondition); @TODO: For later, now use C++ operator
         std::vector<token> vectorCondition;
         auto [bOk, stringError] = compile_expression_s(stringCondition, vectorCondition);
         if(bOk == false) { return { false, stringError }; }

         int32_t iCondIndex = static_cast<int32_t>(m_vectorStatement.size());
         statement stmtWhile_(statement::eKindWhile, std::move(vectorCondition));
         stmtWhile_.m_stringSource = stringTrimmed;
         m_vectorStatement.push_back(std::move(stmtWhile_));

         block frame_;
         frame_.m_eKind = block::eKindWhile;
         frame_.m_iCondIndex = iCondIndex;
         vectorBlock.push_back(std::move(frame_));
         continue;
      }

      // ---- repeat ----------------------------------------------------------
      // Syntax: repeat ... until <condition>
      // The block opener is the `repeat` keyword itself (no `do` / `then`).
      // Compiled layout:
      //   [B]   <body statements>
      //   [U]   eKindIf(until_cond) -> [U+2]   exit when condition TRUE
      //   [U+1] eKindLoopBack       -> [B]
      //   [U+2] (past loop)
      if(stringKeyword == "repeat")
      {
         // Record the body start so we can point LoopBack at it
         int32_t iBodyStart = static_cast<int32_t>(m_vectorStatement.size());

         // Push a frame that records the body start in m_iCondIndex.
         // We reuse eKindWhile; at `until` time we switch to a custom patch.
         block frame_;
         frame_.m_eKind = block::eKindWhile;
         frame_.m_iCondIndex = iBodyStart;          // body start, NOT a condition statement
         vectorBlock.push_back(std::move(frame_));
         continue;
      }

      // ---- until -----------------------------------------------------------
      // Closes a `repeat` block. Syntax: until <condition>
      if(stringKeyword == "until")
      {
         if(vectorBlock.empty() || vectorBlock.back().m_eKind != block::eKindWhile)
         {
            return { false, "[code::compile_lua] 'until' without matching 'repeat' at line " + std::to_string(iLine) };
         }
         if(stringRest.empty())
         {
            return { false, "[code::compile_lua] 'until' without condition at line " + std::to_string(iLine) };
         }

         block frame_ = std::move(vectorBlock.back());
         vectorBlock.pop_back();

         int32_t iBodyStart = frame_.m_iCondIndex; // recorded at `repeat` time

         // Compile the until condition; when TRUE the loop exits
         // std::string stringTranslated = lua_translate_operators_s(stringRest); @TODO: For later, now use C++ operator
         std::vector<token> vectorCondition;
         auto [bOk, stringError] = compile_expression_s(stringRest, vectorCondition);
         if(bOk == false) { return { false, stringError }; }

         // Emit eKindIf(until_cond): true -> jump past loop (past the LoopBack)
         int32_t iUntilCondIndex = static_cast<int32_t>(m_vectorStatement.size());
         statement stmtUntilCond_(statement::eKindIf, std::move(vectorCondition));
         stmtUntilCond_.m_stringSource = stringTrimmed;
         m_vectorStatement.push_back(std::move(stmtUntilCond_));

         // Emit LoopBack -> body start
         statement stmtLoopBack_(statement::eKindLoopBack, iBodyStart);
         m_vectorStatement.push_back(std::move(stmtLoopBack_));

         int32_t iHere = static_cast<int32_t>(m_vectorStatement.size());

         // Patch the until-condition jump: true -> past LoopBack (iHere)
         m_vectorStatement[iUntilCondIndex].set_jump(iHere);

         // Patch break statements
         for(int32_t iBreak : frame_.m_vectorBreak) { m_vectorStatement[iBreak].set_jump(iHere); }

         continue;
      }

      // ---- for -------------------------------------------------------------
      // Syntax: for <var> = <first>, <last> [, <delta>] do
      // Delta defaults to 1 when omitted.  Range is inclusive (Lua semantics).
      if(stringKeyword == "for")
      {
         if(stringRest.empty()) { return { false, "[code::compile_lua] 'for' without arguments at line " + std::to_string(iLine) }; }

         // Strip trailing 'do' from the remainder
         std::string_view stringForHeader = stringRest;
         {
            size_t uDoPos = stringForHeader.rfind("do");
            if(uDoPos != std::string_view::npos)
            {
               bool bWordBoundaryBefore = (uDoPos == 0 || is_whitespace(stringForHeader[uDoPos - 1]));
               bool bWordBoundaryAfter = ((uDoPos + 2) >= stringForHeader.size() || is_whitespace(stringForHeader[uDoPos + 2]));
               if(bWordBoundaryBefore && bWordBoundaryAfter)
                  stringForHeader = trim_s(stringForHeader.substr(0, uDoPos));
            }
         }

         // Split "init, condition, step" at top-level commas (each part is an expression)
         std::string_view piPart_[3];
         if(split_for_header_s(stringForHeader, piPart_) != 3)
            return { false, "[code::compile_lua] 'for' needs 'init, condition, step' at line " + std::to_string(iLine) };

         std::string_view stringFirst = trim_s(piPart_[0]);
         std::string_view stringLast = trim_s(piPart_[1]);
         std::string_view stringDelta = trim_s(piPart_[2]);

         if(stringFirst.empty()) return { false, "[code::compile_lua] 'for' empty init expression at line " + std::to_string(iLine) };
         if(stringLast.empty()) return { false, "[code::compile_lua] 'for' empty condition expression at line " + std::to_string(iLine) };
         if(stringDelta.empty()) return { false, "[code::compile_lua] 'for' empty step expression at line " + std::to_string(iLine) };

         // -- ForInit: init expression, for example i = 1
         {
            std::vector<token> vectorInit;
            auto [bOk, stringError] = compile_expression_s(stringFirst, vectorInit);
            if(bOk == false) { return { false, stringError }; }

            statement stmtInit_(statement::eKindForInit, std::move(vectorInit));
            stmtInit_.m_stringSource = stringTrimmed;
            m_vectorStatement.push_back(std::move(stmtInit_));
         }

         // -- ForCond: condition expression, for example i <= 10
         int32_t iForCondIndex = static_cast<int32_t>(m_vectorStatement.size());
         {
            std::vector<token> vectorCondition;
            auto [bOk, stringError] = compile_expression_s(stringLast, vectorCondition);
            if(bOk == false) { return { false, stringError }; }

            statement stmtCond_(statement::eKindForCondition, std::move(vectorCondition));
            m_vectorStatement.push_back(std::move(stmtCond_));
         }

         // -- ForStep: emitted NOW so we can record its index.
         // Layout:
         //   [ForCond]   condition  -> past loop when false
         //   [ForSkip]   ElseJump   -> body start  (skips step on first entry)
         //   [ForStep]   step expr  -> ForCond
         //   [body...]
         //   [LoopBack]             -> ForStep
         //   [past loop]
         int32_t iForStepIndex = static_cast<int32_t>(m_vectorStatement.size()) + 1; // step is at +1 after the skip

         // Emit ForSkip (unconditional jump over ForStep to body start)
         statement stmtSkip_(statement::eKindElseJump);
         stmtSkip_.m_iJump = iForStepIndex + 1; // body starts at step+1
         m_vectorStatement.push_back(std::move(stmtSkip_));

         // Emit ForStep: step expression, for example i = i + 1
         {
            std::vector<token> vectorStep;
            auto [bOk, stringError] = compile_expression_s(stringDelta, vectorStep);
            if(bOk == false) { return { false, stringError }; }
            expand_for_step_s(m_vectorStatement[iForCondIndex - 1].m_vectorToken, vectorStep);

            statement stmtStep_(statement::eKindForStep, std::move(vectorStep));
            stmtStep_.m_iJump = iForCondIndex; // step -> cond
            m_vectorStatement.push_back(std::move(stmtStep_));
         }                                                                     assert(static_cast<int32_t>(m_vectorStatement.size()) - 1 == iForStepIndex);

         block frame_;
         frame_.m_eKind = block::eKindFor;
         frame_.m_iForCondIndex = iForCondIndex;
         frame_.m_iForStepIndex = iForStepIndex;
         vectorBlock.push_back(std::move(frame_));
         continue;
      }

      // ---- break -----------------------------------------------------------
      if(stringKeyword == "break")
      {
         bool bFoundLoop = false;
         for(int32_t i = static_cast<int32_t>(vectorBlock.size()) - 1; i >= 0; --i)
         {
            if(vectorBlock[i].m_eKind == block::eKindWhile || vectorBlock[i].m_eKind == block::eKindFor)
            {
               int32_t iBreakIndex = static_cast<int32_t>(m_vectorStatement.size());
               m_vectorStatement.emplace_back(statement::eKindBreak);
               vectorBlock[i].m_vectorBreak.push_back(iBreakIndex);
               bFoundLoop = true;
               break;
            }
         }

         if(bFoundLoop == false)
            return { false, "[code::compile_lua] 'break' outside loop at line " + std::to_string(iLine) };

         continue;
      }

      // ---- plain expression -----------------------------------------------
      {
         // std::string stringTranslated = lua_translate_operators_s(stringTrimmed); // @NOTE: keep for later decision on whether to translate operators in expression statements (currently only ~= -> !=)
         std::vector<token> vectorPostfix;
         // auto [bOk, stringError] = compile_expression_s(stringTranslated, vectorPostfix); 

         auto [bOk, stringError] = compile_expression_s(stringTrimmed, vectorPostfix);
         if(bOk == false) { return { false, "[code::compile_lua] expression error at line " + std::to_string(iLine) + ": " + stringError }; }

         if(vectorPostfix.empty() == false)
         {
            statement stmtExpr_(statement::eKindExpression, std::move(vectorPostfix));
            stmtExpr_.m_stringSource = stringTrimmed;
            m_vectorStatement.push_back(std::move(stmtExpr_));
         }
      }

   } // while source not exhausted

   // ## patch all pending ElseJump indices in elseif chains
   // (they are collected in m_vectorBreak of closed if-frames; any still on
   //  the stack here indicate an unclosed block)

   if(vectorBlock.empty() == false) { return { false, "[code::compile_lua] " + std::to_string(vectorBlock.size()) + " unclosed block(s) at end of source" }; }

   return { true,{} };
}


// ===========================================================================
// code::execute
// ===========================================================================

/**
 * @brief Execute all compiled statements.
 *
 * The executor is a plain integer loop with a switch.  No virtual calls.
 * `token::calculate_s` is called at most once per statement.
 *
 * @param runtime_  runtime context (variables, methods, globals)
 * @param pResult   if non-null, receives the value produced by the last
 *                  expression statement that was actually executed
 * @return { true, "" } on success, { false, error-message } on first error
 */
std::pair<bool, std::string> code::execute(runtime& runtime_, value* pResult) const
{
   struct saved_parameter
   {
      const std::string& name() const { return m_stringName; }
      bool existed() const { return m_bExisted; }

      std::string m_stringName;     // name of the parameter variable
      bool m_bExisted = false;      // true if the variable existed before the function call
      value::variant_t m_variantOld;// old value of the variable (if it existed)
   };

   struct call_frame
   {
      int32_t m_iReturnPC = -1;     // program counter to return to after function call
      std::vector<saved_parameter> m_vectorSavedParameter; // saved parameter variables to restore after function call
   };

   const int32_t iCount = static_cast<int32_t>(m_vectorStatement.size());
   int32_t iPC = 0;
   value valueLast;
   std::vector<call_frame> vectorCallFrame;

   auto restore_call_frame_ = [&runtime_](call_frame& frame_)
      {
         for(const saved_parameter& saved_ : frame_.m_vectorSavedParameter)
         {
            if(saved_.existed() == true) { runtime_.set_variable(saved_.name(), saved_.m_variantOld); }
            else { runtime_.set_variable(saved_.name(), nullptr); }
         }
      };

   while(iPC < iCount)
   {
      const statement& statement_ = m_vectorStatement[static_cast<size_t>(iPC)];

#ifndef NDEBUG
      unsigned uKind_d = static_cast<unsigned>(statement_.get_kind());
      auto stringKind_d = statement::kind_to_string_s(uKind_d);
#endif

      switch(statement_.get_kind())
      {
         // ## plain expression ..................................................
      case statement::eKindExpression:
      case statement::eKindForInit:
      {
         if(statement_.has_tokens())
         {
            auto [bOk, stringError] = token::calculate_s(statement_.m_vectorToken, &valueLast, runtime_);
            if(bOk == false) return { false, "[code::execute] " + stringError + " in: " + std::string(statement_.m_stringSource) };
         }
         ++iPC;
         break;
      }

      // ## if / while / for-cond: evaluate condition, branch on false ........
      case statement::eKindIf:
      case statement::eKindWhile:
      case statement::eKindForCondition:
      {
         value valueCondition;
         if(statement_.has_tokens())
         {
            auto [bOk, stringErr] = token::calculate_s(statement_.m_vectorToken, &valueCondition, runtime_);
            if(bOk == false) { return { false, "[code::execute] condition error: " + stringErr }; }
         }

         if(valueCondition.as_bool())
         {
            ++iPC; // condition true: fall into body
         }
         else
         {
            if(statement_.jump() < 0) { return { false, "[code::execute] unpatched jump in condition statement" }; }
            iPC = statement_.jump(); // condition false: jump past block
         }
         break;
      }

      // ## for-step: run step expression then jump back to condition .........
      case statement::eKindForStep:
      {
         if(statement_.has_tokens())
         {
            auto [bOk, stringErr] = token::calculate_s(statement_.m_vectorToken, &valueLast, runtime_);
            if(bOk == false) { return { false, "[code::execute] for-step error: " + stringErr }; }
         }

         if(statement_.jump() < 0) { return { false, "[code::execute] unpatched jump in for-step statement" }; }
         iPC = statement_.jump(); // jump back to ForCond
         break;
      }

      // ## call user-defined function ..........................................
      case statement::eKindFunctionCall:
      {
         int32_t iFunctionIndex = statement_.jump();
         if(iFunctionIndex < 0 || iFunctionIndex >= static_cast<int32_t>(m_vectorFunction.size()))
         {
            return { false, "[code::execute] invalid function call target" };
         }

         const script_function& function_ = m_vectorFunction[static_cast<size_t>(iFunctionIndex)];
         if(statement_.m_vectorArgumentToken.size() != function_.m_vectorParameter.size())
         {
            return { false, "[code::execute] function argument count mismatch for " + std::string(function_.m_stringName) };
         }

         call_frame frame_;
         frame_.m_iReturnPC = iPC + 1;
         frame_.m_vectorSavedParameter.reserve(function_.m_vectorParameter.size());

         for(size_t u = 0; u < function_.m_vectorParameter.size(); ++u)
         {
            value valueArgument;
            auto [bOk, stringError] = token::calculate_s(statement_.m_vectorArgumentToken[u], &valueArgument, runtime_);
            if(bOk == false)
            {
               return { false, "[code::execute] function argument evaluation error: " + stringError };
            }

            saved_parameter saved_;
            saved_.m_stringName = std::string(function_.m_vectorParameter[u]);
            int iIndex = runtime_.find_variable(function_.m_vectorParameter[u]);
            if(iIndex >= 0)
            {
               saved_.m_bExisted = true;
               saved_.m_variantOld = runtime_.get_variable(static_cast<size_t>(iIndex));
            }

            runtime_.set_variable(function_.m_vectorParameter[u], static_cast<value::variant_t&>(valueArgument));
            frame_.m_vectorSavedParameter.push_back(std::move(saved_));
         }

         vectorCallFrame.push_back(std::move(frame_));
         iPC = function_.m_iEntryIndex;
         break;
      }

      // ## return from user-defined function ...................................
      case statement::eKindReturn:
      {
         if(vectorCallFrame.empty())
         {
            return { false, "[code::execute] return without active function call" };
         }

         call_frame frame_ = std::move(vectorCallFrame.back());
         vectorCallFrame.pop_back();
         restore_call_frame_(frame_);

         iPC = frame_.m_iReturnPC;
         break;
      }

      // ## unconditional jumps (else-skip, loop-back, break, continue) .......
      case statement::eKindElseJump:
      case statement::eKindLoopBack:
      case statement::eKindBreak:
      case statement::eKindContinue:
      case statement::eKindFunctionSkip:
      {
         if(statement_.jump() < 0) { return { false, "[code::execute] unpatched unconditional jump" }; }
         iPC = statement_.jump();
         break;
      }

      default: { return { false, "[code::execute] unknown statement kind" }; }
      } // switch
   } // while

   if(pResult != nullptr) { *pResult = valueLast; }

   return { true,{} };
}


// ===========================================================================
// code::dump  (debug helper)
// ===========================================================================

/**
 * @brief Return a human-readable representation of the compiled statements.
 *
 * Useful for verifying compiler output and debugging jump targets.
 */
std::string code::dump() const
{
   static const char* ppiKeyDescription_s[] =
   {
      "Expression ",
      "If         ",
      "ElseJump   ",
      "While      ",
      "LoopBack   ",
      "ForInit    ",
      "ForCond    ",
      "ForStep    ",
      "Break      ",
      "Continue   ",
      "FuncCall   ",
      "Return     ",
      "FuncSkip   ",
   };

   std::string stringOut;
   stringOut.reserve(m_vectorStatement.size() * 48);

   for(size_t u = 0; u < m_vectorStatement.size(); ++u)
   {
      const statement& statement_ = m_vectorStatement[u];
      uint8_t uKind = static_cast<uint8_t>(statement_.m_eKind);

      // index
      stringOut += '[';
      stringOut += std::to_string(u);
      stringOut += ']';
      if(u < 10) { stringOut += ' '; }
      if(u < 100) { stringOut += ' '; }
      stringOut += ' ';

      // kind
      if(uKind < sizeof(ppiKeyDescription_s) / sizeof(ppiKeyDescription_s[0]))
         stringOut += ppiKeyDescription_s[uKind];
      else
         stringOut += "Unknown  ";

      // jump
      if(statement_.m_iJump >= 0)
      {
         stringOut += "-> ";
         stringOut += std::to_string(statement_.m_iJump);
         stringOut += ' ';
      }
      else
      {
         stringOut += "         ";
      }

      // source
      if(statement_.m_stringSource.empty() == false)
      {
         stringOut += '`';
         stringOut += statement_.m_stringSource.substr(0, 60);
         if(statement_.m_stringSource.size() > 60) stringOut += "...";
         stringOut += '`';
      }

      // token count
      if(statement_.m_vectorToken.empty() == false)
      {
         stringOut += "  (";
         stringOut += std::to_string(statement_.m_vectorToken.size());
         stringOut += " tokens)";
      }

      stringOut += '\n';
   }

   return stringOut;
}

_GD_EXPRESSION_END
