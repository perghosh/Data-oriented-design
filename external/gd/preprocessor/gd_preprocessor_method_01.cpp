// @FILE [tag: preprocessor, method] [summary: Implementation of the 'pp' method group] [description: Text helper methods for use inside preprocessor macros: pp::center, pp::pad and pp::wrap.] [name: gd_preprocessor_method_01.cpp] [type: source]

#include <cstdint>
#include <string_view>

#include "gd_preprocessor_method_01.h"

_GD_EXPRESSION_BEGIN

std::pair<bool, std::string> pp_center_g(const std::vector<value>& vectorArgument, value* pvalueResult)
{
   if( vectorArgument.size() < 2 ) { return { false, "pp_center_g - expected at least 2 arguments" }; }

   const std::string stringText = vectorArgument[0].as_string();
   int64_t iWidth = vectorArgument[1].as_integer();
   if( iWidth < 0 ) { iWidth = 0; }

   if( stringText.size() >= static_cast<size_t>(iWidth) )
   {
      *pvalueResult = value(stringText);
      return { true, "" };
   }

   const size_t uTotal = static_cast<size_t>(iWidth) - stringText.size();
   const size_t uLeft  = uTotal / 2;
   std::string stringResult(uLeft, ' ');
   stringResult += stringText;
   stringResult.append(uTotal - uLeft, ' ');

   *pvalueResult = value(stringResult);
   return { true, "" };
}

std::pair<bool, std::string> pp_pad_g(const std::vector<value>& vectorArgument, value* pvalueResult)
{
   if( vectorArgument.size() < 2 ) { return { false, "pp_pad_g - expected at least 2 arguments" }; }

   const std::string stringText = vectorArgument[0].as_string();
   int64_t iWidth = vectorArgument[1].as_integer();
   if( iWidth < 0 ) { iWidth = 0; }

   if( stringText.size() >= static_cast<size_t>(iWidth) )
   {
      *pvalueResult = value(stringText);
      return { true, "" };
   }

   std::string stringResult(static_cast<size_t>(iWidth) - stringText.size(), ' ');
   stringResult += stringText;

   *pvalueResult = value(stringResult);
   return { true, "" };
}

std::pair<bool, std::string> pp_wrap_g(const std::vector<value>& vectorArgument, value* pvalueResult)
{
   if( vectorArgument.size() < 2 ) { return { false, "pp_wrap_g - expected at least 2 arguments" }; }

   const std::string stringText = vectorArgument[0].as_string();
   int64_t iWidth = vectorArgument[1].as_integer();
   if( iWidth < 1 ) { iWidth = 1; }

   // ## greedy word wrap: collect words, start a new line when the width would be exceeded
   std::string stringResult;
   std::string stringLine;
   size_t uWordStart = 0;
   auto addWord_ = [&](const std::string_view& stringWord)
   {
      if( stringLine.empty() )
      {
         stringLine = std::string(stringWord);
      }
      else if( stringLine.size() + 1 + stringWord.size() <= static_cast<size_t>(iWidth) )
      {
         stringLine += " ";
         stringLine += stringWord;
      }
      else
      {
         if( stringResult.empty() == false ) { stringResult += "\n"; }
         stringResult += stringLine;
         stringLine = std::string(stringWord);
      }
   };

   for( size_t u = 0; u <= stringText.size(); ++u )
   {
      if( u == stringText.size() || stringText[u] == ' ' || stringText[u] == '\n' || stringText[u] == '\t' )
      {
         if( u > uWordStart ) { addWord_(stringText.substr(uWordStart, u - uWordStart)); uWordStart = u; }
      }
   }

   if( stringLine.empty() == false )
   {
      if( stringResult.empty() == false ) { stringResult += "\n"; }
      stringResult += stringLine;
   }

   *pvalueResult = value(stringResult);
   return { true, "" };
}

_GD_EXPRESSION_END
