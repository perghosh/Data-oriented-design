// @FILE [tag: expression] [description: Implementation of expression functionality] [name: gd_expression.cpp] [type: source]
/**
 * @file gd_expression.cpp
 *
 * @brief
 *
 */

#include <array>
#include <cstring> 


#include "gd_expression.h"

_GD_EXPRESSION_BEGIN

namespace {

   /// @brief precedence for single character operators, filled at compile time so there is no
   /// hand counted 256 entry table. Everything not listed ('=' and non operators) is 0.
   constexpr std::array<uint8_t, 256> arrayPrecedence_g = []() constexpr
      {
         std::array<uint8_t, 256> array_{};
         array_['|'] = 2; array_['&'] = 2;
         array_['<'] = 3; array_['>'] = 3;
         array_['+'] = 4; array_['-'] = 4;
         array_['*'] = 5; array_['/'] = 5; array_['%'] = 5;
         array_['^'] = 6;
         return array_;
      }();
} // namespace

/** --------------------------------------------------------------------------- to_precedence
 * Returns precedence level for an operator, used by the shunting yard algorithm in the compile functions.
 * Higher values indicate higher precedence. Single characters use a lookup table, multi character
 * operators are filtered on the first character.
 *
 *    0   =  +=  -=  *=  /=  %=  &=  |=  ^=  <<=  >>=   (assignment, lowest, right associative)
 *    1   ||
 *    2   &&  &  |
 *    3   <  >  <=  >=  ==  !=
 *    4   +  -
 *    5   *  /  %
 *    6   ^
 *
 * @param piOperator the operator to check
 * @return int precedence level (0 for assignment, unknown operators and non-operators)
 */
int to_precedence_g(const char* piOperator, tag_optimize)
{                                                                                                  assert(piOperator != nullptr); 
                                                                                                   assert(piOperator[0] != '\0');
   if(piOperator[1] == '\0') { return arrayPrecedence_g[static_cast<uint8_t>(piOperator[0])]; } // direct lookup

   // ## multi character operators, first character as filter
   //    Only the first two characters are tested, operator names are often views into
   //    source text and are not null-terminated. Three character operators (<<= >>=) never match.
   switch(piOperator[0])
   {
   case '&': if(piOperator[1] == '&') return 2; break;                        // &&
   case '|': if(piOperator[1] == '|') return 1; break;                        // ||
   case '<':                                                                  // <=
   case '>':                                                                  // >=
   case '=':                                                                  // ==
   case '!': if(piOperator[1] == '=') return 3; break;                        // !=
   }

   return 0;                                                                   // compound assignment (+= -= ...) and unknown operators, same level as "="
}

/// get the precedence of the operator
int to_precedence_g(const char iOperator, tag_optimize)
{
   char pi_[2] = { iOperator, '\0' };
   auto iPrecedence = to_precedence_g(pi_, tag_optimize{});
   return iPrecedence;
}

/// get the precedence of the operator, same table as the optimized version (one source of truth)
int to_precedence_g(const char* piOperator)
{
   return to_precedence_g(piOperator, tag_optimize{});
}

/// get the precedence of the operator
int to_precedence_g(const char iOperator)
{
   return to_precedence_g(iOperator, tag_optimize{});
}



/** --------------------------------------------------------------------------- is_code
 * Check if a character is a valid code character (not whitespace or non-code)
 * @param iCharacter the character to check
 * @return int 1 if valid code character, 0 if whitespace or non-code
 */
int is_code_g(char iCharacter)
{
   // Static lookup table initialized once
   // 1 = valid code character excluding space, 0 = whitespace or non-code character
   static const uint8_t puCodeLookup[256] = {
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // 0-15 (control chars)
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // 16-31 (control chars)
      0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  // 32-47 (space, !"#$%&'()*+,-./)
      1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  // 48-63 (0-9:;<=>?)
      1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  // 64-79 (@A-O)
      1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  // 80-95 (P-Z[\]^_)
      1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  // 96-111 (`a-o)
      1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,  // 112-127 (p-z{|}~DEL)
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // 128-143
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // 144-159
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // 160-175
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // 176-191
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // 192-207
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // 208-223
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // 224-239
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0   // 240-255
   };

   // Space character (ASCII 32) is specifically marked as 0 (not a code character)
   // All printable ASCII characters (33-126) are marked as 1 (valid code characters)

   return puCodeLookup[static_cast<uint8_t>(iCharacter)];  // direct lookup - O(1) time complexity
}



_GD_EXPRESSION_END
