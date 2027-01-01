// @FILE [tag: expression, method, 01] [description: Implementation of expression method 01 functionality] [name: gd_expression_method_01.cpp] [type: source]
#include <algorithm>
#include <cmath>

#include "../gd_binary.h"
#include "../gd_translate.h"

#include "../math/gd_math_string.h"  //math related methods

#include "gd_expression_method_01.h"

_GD_EXPRESSION_BEGIN 

//============================================================================
//============================================================ default methods
//============================================================================


/// 
std::pair<bool, std::string> average_g(std::span<const value> vectorArgument, value* pvalueResult)
{
   if( vectorArgument.empty() ) return { false, "average requires at least 1 argument" };
   double dSum = 0.0;
   for( const auto& v : vectorArgument ) { dSum += v.as_double(); }
   *pvalueResult = value(dSum / static_cast<double>(vectorArgument.size()));
   return { true, "" };
}

/// Return the length of a string.
std::pair<bool, std::string> length_g( std::span<const value> vectorArgument, value* pvalueResult )
{                                                                                                  assert( vectorArgument.size() > 0 );
   const auto& v_ = vectorArgument[0];
   if( v_.is_string() == false ) { return {false, "length_g - Invalid argument type"}; }

   auto string_ = vectorArgument[0].as_string_view();
   *pvalueResult = static_cast<int64_t>( string_.length() );
 
   return { true, "" };
}


/// Return the maximum of multiple values. If the first argument is a string, all arguments will be treated
/// as strings and the lexicographically maximum string will be returned. Otherwise, all arguments will be
/// treated as numbers and the maximum number will be returned.
std::pair<bool, std::string> max_g(std::span<const value> vectorArgument, value* pvalueResult)
{
   if( vectorArgument.empty() ) return { false, "max requires at least 1 argument" };

   if( vectorArgument.front().is_string() == true )
   {
      // ## Find lexicographically maximum string
      std::string stringMax = vectorArgument[0].as_string();
      for( size_t i = 1; i < vectorArgument.size(); ++i )
      {
         std::string stringCurrent = vectorArgument[i].as_string();
         if( stringCurrent > stringMax ) { stringMax = stringCurrent; }
      }
      *pvalueResult = value(stringMax);
   }
   else
   {
      // ## Find maximum number
      double dMax = vectorArgument[0].as_double();
      for( size_t i = 1; i < vectorArgument.size(); ++i )
      {
         double d_ = vectorArgument[i].as_double();
         if( d_ > dMax ) { dMax = d_; }
      }
      *pvalueResult = value(dMax);
   }
   
   return { true, "" };
}

/// Return the minimum of multiple values. If the first argument is a string, all arguments will be treated
/// as strings and the lexicographically minimum string will be returned. Otherwise, all arguments will be
/// treated as numbers and the minimum number will be returned.
std::pair<bool, std::string> min_g(std::span<const value> vectorArgument, value* pvalueResult)
{
   if( vectorArgument.empty() ) return { false, "min requires at least 1 argument" };

   // Check first value if it is string or number
   if( vectorArgument.front().is_string() == true )
   {
      // Find lexicographically minimum string
      std::string stringMin = vectorArgument[0].as_string();
      for( size_t i = 1; i < vectorArgument.size(); ++i )
      {
         std::string stringCurrent = vectorArgument[i].as_string();
         if( stringCurrent < stringMin ) { stringMin = stringCurrent; }
      }
      *pvalueResult = value(stringMin);
   }
   else
   {
      // ## Find minimum number
      double dMin = vectorArgument[0].as_double();
      for( size_t i = 1; i < vectorArgument.size(); ++i )
      {
         double d_ = vectorArgument[i].as_double();
         if( d_ < dMin ) { dMin = d_; }
      }
      *pvalueResult = value(dMin);
   }
   
   return { true, "" };
}

/// Return true if all arguments evaluate to true (logical AND across all arguments).
/// Arguments are treated as booleans according to the value's truthiness.
std::pair<bool, std::string> all_true_g(std::span<const value> vectorArgument, value* pvalueResult)
{
   if( vectorArgument.empty() ) return { false, "all_true requires at least 1 argument" };

   for( const auto& v : vectorArgument )
   {
      bool bValue = v.as_bool(); // Convert value to boolean using its truthiness
      if( bValue == false )
      {
         *pvalueResult = value(false);
         return { true, "" };
      }
   }
   *pvalueResult = value(true);
   return { true, "" };
}

/// Return true if any argument evaluates to true (logical OR across all arguments).
/// Arguments are treated as booleans according to the value's truthiness.
std::pair<bool, std::string> any_true_g(std::span<const value> vectorArgument, value* pvalueResult)
{
   if( vectorArgument.empty() ) return { false, "any_true requires at least 1 argument" };

   for( const auto& v : vectorArgument )
   {
      bool bValue = v.as_bool(); // Convert value to boolean using its truthiness
      if( bValue == true )
      {
         *pvalueResult = value(true);
         return { true, "" };
      }
   }
   *pvalueResult = value(false);
   return { true, "" };
}

/// Sum multiple numbers or concatenate strings and return the result. If the first argument is a
/// string, all arguments will be treated as strings and concatenated. Otherwise, all arguments
/// will be treated as numbers and summed.
std::pair<bool, std::string> sum_g(std::span<const value> vectorArgument, value* pvalueResult)
{
   if( vectorArgument.empty() ) return { false, "sum requires at least 1 argument" };

   // ## Check first value if it is string or number
   if( vectorArgument.front().is_string() == true )                           // if first value is string, we will concatenate all values as strings, otherwise we will sum them as numbers
   {
      std::string stringResult;
      // ## Concatenate all values as strings, note that vector is in reverse order, so we will concatenate them in reverse order to get the correct result
      for( auto it = vectorArgument.rbegin(), itEnd = vectorArgument.rend(); it != itEnd; ++it )
      {
         stringResult += it->as_string();
      }
      *pvalueResult = value(stringResult);
   }
   else
   {
      double dSum = 0.0;
      for( const auto& v : vectorArgument ) { dSum += v.as_double(); }
      *pvalueResult = value(dSum);
   }

   return { true, "" };
}

/// Return the median value from a list of numbers.
/// If the first argument is a string, all arguments will be treated as strings and the median
/// string (lexicographically middle) will be returned. Otherwise, numeric median is returned.
std::pair<bool, std::string> median_g(std::span<const value> vectorArgument, value* pvalueResult)
{
   if( vectorArgument.empty() ) return { false, "median requires at least 1 argument" };

   if( vectorArgument.front().is_string() == true )                           // Check if first value is string or number
   {
      // ## Collect all strings
      std::vector<std::string> vectorStrings;
      for( const auto& v_ : vectorArgument ) { vectorStrings.push_back(v_.as_string()); }
      
      std::sort(vectorStrings.begin(), vectorStrings.end());                  // Sort strings lexicographically
      
      // ## Find median
      size_t uSize = vectorStrings.size();
      std::string stringMedian;
      if( uSize % 2 == 0 )
      {
         stringMedian = vectorStrings[uSize / 2 - 1];                         // Even number of strings - return the lower median (or could average? Usually pick lower for strings)
      }
      else { stringMedian = vectorStrings[uSize / 2]; }                       // Odd number of strings
      
      *pvalueResult = value(stringMedian);
   }
   else
   {
      // ## Collect all numbers
      std::vector<double> vectorNumbers;
      for( const auto& v : vectorArgument ) { vectorNumbers.push_back(v.as_double()); }
      
      std::sort(vectorNumbers.begin(), vectorNumbers.end());                 // Sort numbers
      
      // ## Find median
      size_t size = vectorNumbers.size();
      double dMedian;
      if( size % 2 == 0 ) { dMedian = (vectorNumbers[size / 2 - 1] + vectorNumbers[size / 2]) / 2.0; } // Even number of values - average the two middle values
      else { dMedian = vectorNumbers[size / 2]; }                             // Odd number of values
      
      *pvalueResult = value(dMedian);
   }
   
   return { true, "" };
}


/// Calculate the sample standard deviation of a list of numbers.
/// Only works with numeric arguments.
std::pair<bool, std::string> stddev_g(std::span<const value> vectorArgument, value* pvalueResult)
{
   if( vectorArgument.empty() ) return { false, "stddev requires at least 1 argument" };
   
   // Calculate mean first
   double dSum = 0.0;
   for( const auto& v : vectorArgument ) { dSum += v.as_double(); }
   double dMean = dSum / vectorArgument.size();
   
   // Calculate sum of squared differences
   double dSumSqDiff = 0.0;
   for( const auto& v : vectorArgument )
   {
      double dDiff = v.as_double() - dMean;
      dSumSqDiff += dDiff * dDiff;
   }
   
   // Sample standard deviation (use n-1 for sample variance)
   double variance = dSumSqDiff / (vectorArgument.size() - 1);
   double dStdDev = std::sqrt(variance);
   
   *pvalueResult = value(dStdDev);
   return { true, "" };
}


/// Return the product of multiple numbers.
/// If the first argument is a string, returns an error since product doesn't make sense for strings.
std::pair<bool, std::string> product_g(std::span<const value> vectorArgument, value* pvalueResult)
{
   if( vectorArgument.empty() ) return { false, "product requires at least 1 argument" };
 
   double dProduct = 1.0;
   for( const auto& v : vectorArgument ) { dProduct *= v.as_double(); }
   *pvalueResult = value(dProduct);
   return { true, "" };
}

/// Calculate the sample variance of a list of numbers.
/// Only works with numeric arguments.
std::pair<bool, std::string> variance_g(std::span<const value> vectorArgument, value* pvalueResult)
{
   if( vectorArgument.empty() ) return { false, "variance requires at least 1 argument" };
   
   // Calculate mean first
   double dSum = 0.0;
   for( const auto& v : vectorArgument ) { dSum += v.as_double(); }
   double dMean = dSum / vectorArgument.size();
   
   // Calculate sum of squared differences
   double dSumSqDiff = 0.0;
   for( const auto& v : vectorArgument )
   {
      double dDiff = v.as_double() - dMean;
      dSumSqDiff += dDiff * dDiff;
   }
   
   // Sample variance (use n-1 for sample variance)
   double dVariance = dSumSqDiff / (vectorArgument.size() - 1);
   
   *pvalueResult = value(dVariance);
   return { true, "" };
}

/// Return the first non-null value from the list of arguments.
/// If all arguments are null, returns null.
/// This function handles any value types (strings, numbers, booleans, etc.)
std::pair<bool, std::string> coalesce_g(std::span<const value> vectorArgument, value* pvalueResult)
{
   if( vectorArgument.empty() ) return { false, "coalesce requires at least 1 argument" };

   // Arguments are in reverse call order (popped from the stack), so iterate backwards to find the first non-null value
   for( auto it = vectorArgument.rbegin(); it != vectorArgument.rend(); ++it )
   {
      if( !it->is_null() )
      {
         *pvalueResult = *it;
         return { true, "" };
      }
   }
   
   *pvalueResult = value();                                                  // If all arguments are null, return null
   return { true, "" };
}

/// Check if a value exists (is not null) and return the value if it exists, otherwise return null.
std::pair<bool, std::string> exists_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 1);
   const auto& v_ = vectorArgument[1];

   bool bExists = false;

   if( v_.is_bool() == true ) { bExists = v_.as_bool(); }
   else if( v_.is_null() == false ) { bExists = true; }
   
   if( bExists == true )
   {
      *pvalueResult = vectorArgument[0];
      return { true, "" };
   }
   else
   {
      *pvalueResult = value();                                                  // return null if value does not exist
      return { true, "" };
   }
}
   

/// Calculate absolute value
std::pair<bool, std::string> abs_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];
   
   if( v_.is_integer() )
   {
      int64_t iValue = v_.as_integer();
      *pvalueResult = (iValue < 0) ? -iValue : iValue;
   }
   else if( v_.is_double() )
   {
      double dValue = v_.as_double();
      *pvalueResult = (dValue < 0.0) ? -dValue : dValue;
   }
   else
   {
      return { false, "abs_g - Invalid argument type" };
   }
   
   return { true, "" };
}

/// Round number to nearest integer or specified decimal places
std::pair<bool, std::string> round_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];
   
   int64_t iDecimals = 0;
   if( vectorArgument.size() > 1 && vectorArgument[1].is_integer() )
   {
      iDecimals = vectorArgument[1].as_integer();
   }
   
   if( v_.is_integer() )
   {
      *pvalueResult = v_.as_integer();
   }
   else if( v_.is_double() )
   {
      double dValue = v_.as_double();
      
      if( iDecimals == 0 )
      {
         *pvalueResult = static_cast<int64_t>(std::round(dValue));
      }
      else
      {
         double dMultiplier = std::pow(10.0, static_cast<double>(iDecimals));
         *pvalueResult = std::round(dValue * dMultiplier) / dMultiplier;
      }
   }
   else
   {
      return { false, "round_g - Invalid argument type" };
   }
   
   return { true, "" };
}

/// Calculate floor of number
std::pair<bool, std::string> floor_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];

   if( v_.is_integer() ) { *pvalueResult = v_.as_integer(); }
   else if( v_.is_double() ) { *pvalueResult = static_cast<int64_t>(std::floor(v_.as_double())); }
   else { return { false, "floor_g - Invalid argument type" }; }
   
   return { true, "" };
}

/// Calculate ceiling of number
std::pair<bool, std::string> ceil_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];
   
   if( v_.is_integer() ) { *pvalueResult = v_.as_integer(); }
   else if( v_.is_double() ) { *pvalueResult = static_cast<int64_t>(std::ceil(v_.as_double())); }
   else { return { false, "ceil_g - Invalid argument type" }; }
   
   return { true, "" };
}

/// Conditional: returns second argument if first is true, third argument otherwise
std::pair<bool, std::string> if_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 2);
   const auto& condition_ = vectorArgument[2];
   const auto& true_value_ = vectorArgument[1];
   const auto& false_value_ = vectorArgument[0];
   
   if( condition_.is_bool() == false ) { return {false, "if_g - First argument must be boolean"}; }
   
   *pvalueResult = condition_.as_bool() ? true_value_ : false_value_;
   return { true, "" };
}

/// Check if value is null
std::pair<bool, std::string> is_null_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];
   
   *pvalueResult = v_.is_null();
   return { true, "" };
}

/// Check if value is not null
std::pair<bool, std::string> is_not_null_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];
   
   *pvalueResult = (v_.is_null() == false);
   return { true, "" };
}

//============================================================================
//============================================================= string methods
//============================================================================

/// Converts the first argument to lower case and returns it as a string.
std::pair<bool, std::string> tolower_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);                       
   const auto& v_ = vectorArgument[0];
   if( v_.is_string() == false ) 
   { 
      if( v_.is_null() == true ) 
      {
         *pvalueResult = v_;                                                  // do nothing for null values
         return { true, "" };
      }
      return {false, "tolower_g - Invalid argument type"}; 
   }

   std::string stringResult = v_.as_string();
   std::transform(stringResult.begin(), stringResult.end(), stringResult.begin(), [](unsigned char i) { return std::tolower(i); });

   *pvalueResult = stringResult;

   return { true, "" };
}

/// Converts the first argument to upper case and returns it as a string.
std::pair<bool, std::string> toupper_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);                       
   const auto& v_ = vectorArgument[0];
   if( v_.is_string() == false ) 
   { 
      if( v_.is_null() == true ) 
      {
         *pvalueResult = v_;                                                  // do nothing for null values
         return { true, "" };
      }
      return {false, "toupper_g - Invalid argument type"}; 
   }

   std::string stringResult = v_.as_string();
   std::transform(stringResult.begin(), stringResult.end(), stringResult.begin(), [](unsigned char i) { return std::toupper(i); });

   *pvalueResult = stringResult;

   return { true, "" };
}

/// Count the number of occurrences of a word (needle) in text (haystack).
std::pair<bool, std::string> count_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 1);
   const auto& haystack_ = vectorArgument[1];
   const auto& needle_ = vectorArgument[0];
   if( haystack_.is_string() && needle_.is_string() )
   {
      auto stringText = haystack_.as_string_view();
      auto stringWord = needle_.as_string_view();
      size_t uCount = 0;
      size_t uPosition = stringText.find(stringWord);
      while(uPosition != std::string_view::npos)
      {
         ++uCount;
         uPosition = stringText.find(stringWord, uPosition + stringWord.size());
      }
      *pvalueResult = static_cast<int64_t>(uCount);
      return { true, "" };
   }

   return { false, "count_g - Invalid argument type" };
}

/// Reversible encryption/decryption for magic link URLs
/// Usage: crypt(text) or crypt(text, key) or crypt(text, key, direction)
/// - text: The string to encrypt/decrypt (required)
/// - key: Optional XOR key (uses server default if not provided)
/// - direction: Optional "encrypt" or "decrypt" (auto-detected if omitted)
/// Returns: base64 encoded encrypted string or decrypted original text
std::pair<bool, std::string> crypt_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 1);
   int iArgumentIndex = (int)vectorArgument.size() - 1;
   const auto& input_ = vectorArgument[iArgumentIndex];
   iArgumentIndex--;

   if(input_.is_null()) { *pvalueResult = input_; return { true, "" }; }       // Handle null gracefully

   if(input_.is_string() == false ) return { false, "crypt_g - Input must be a string" };

   auto stringInput = input_.as_string();

   // ## Determine mode (encrypt/decrypt) and key .............................
   bool bEncrypt = true; // Default to encrypt mode
   std::string stringKey;

   if(iArgumentIndex >= 0)
   {
      const auto& arg1_ = vectorArgument[iArgumentIndex];
      if(arg1_.is_string())
      {
         stringKey = arg1_.as_string();
         iArgumentIndex--;
      }
   }

   if(iArgumentIndex >= 0)
   {
      const auto& arg2_ = vectorArgument[iArgumentIndex];
      if(arg2_.is_string())
      {
         auto stringDir = arg2_.as_string();
         std::transform(stringDir.begin(), stringDir.end(), stringDir.begin(), ::tolower);
         bEncrypt = (stringDir[0] == 'e' || stringDir[0] == 'E');
      }
   }


   // ## Simple XOR encryption/decryption function
   auto xor_cipher_ = [](std::string_view stringInput, std::string_view stringKey) -> std::string {
      if(stringKey.empty()) { return std::string(stringInput); }

      std::string stringResult;
      stringResult.reserve(stringInput.length());

      for(size_t u = 0; u < stringInput.length(); ++u)
      {
         stringResult += stringInput[u] ^ stringKey[u % stringKey.length()];
      }

      return stringResult;
      };

   // ## Generate random IV for unique outputs (16 bytes)
   auto generate_iv_ = []() -> std::string {
      std::string stringIV;
      stringIV.resize(16);
      for(size_t i = 0; i < 16; ++i)
      {
         stringIV[i] = static_cast<char>(rand() & 0xFF);
      }
      return stringIV;
      };

   // ## Perform encryption using YOUR gd_translate library
   if(bEncrypt == true)
   {
      std::string stringIV = generate_iv_();                                   // Step 1: Generate random IV (ensures unique URLs each time)
      std::string stringXored = xor_cipher_(stringInput, stringKey);           // Step 2: XOR encrypt the input
      std::string stringCombined = stringIV + stringXored;                     // Step 3: Combine IV + encrypted data

      // Step 4: Use gd_translate::base64_encode_g for encoding
      *pvalueResult = gd::translate::base64_encode_g(stringCombined.c_str(), stringCombined.length(), gd::translate::tag_string{});
   }
   // ## Perform decryption using YOUR gd_translate library
   else
   {
      // Step 1: Use gd_translate::base64_decode_g
      auto stringDecoded = gd::translate::base64_decode_g(stringInput.c_str(), stringInput.length(), gd::translate::tag_string{});

      if(stringDecoded.length() < 16) { return { false, "crypt_g - Invalid data, too short" }; }

      // Step 2: Extract IV (first 16 bytes) and encrypted data
      std::string stringIV = stringDecoded.substr(0, 16);
      std::string stringXored = stringDecoded.substr(16);

      // Step 3: XOR decrypt (same as encrypt for XOR)
      std::string stringOriginal = xor_cipher_(stringXored, stringKey);

      *pvalueResult = stringOriginal;
   }

   return { true, "" };
}

/// Find the position of the first occurrence of word (needle) in text (haystack). Returns -1 if not found.
/// takes three arguments, the third argument is the offset to start searching from (default is 0)
std::pair<bool, std::string> find_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 2);
   const auto& text_ = vectorArgument[2];
   const auto& word_ = vectorArgument[1];
   const auto& offset_ = vectorArgument[0];

   if( offset_.is_integer() && text_.is_string() && word_.is_string() )
   {
      auto uOffset = static_cast<size_t>( std::max(static_cast<int64_t>(offset_.as_integer()), int64_t{0}) );
      auto stringText = text_.as_string_view();
      auto stringWord = word_.as_string_view();
      auto uPosition = stringText.find(stringWord, uOffset);
      *pvalueResult = (uPosition != std::string_view::npos) ? static_cast<int64_t>(uPosition) : -1;
      return { true, "" };
   }

   return { false, "find_g - Invalid argument type" };
}

/// Check if any of the needles (all arguments except last, that is first)
std::pair<bool, std::string> has_g( std::span<const value> vectorArgument, value* pvalueResult )
{
   if( vectorArgument.empty() ) return { false, "has requires at least 1 argument" };

   std::string stringTemporary;
   std::string_view stringHaystack;
   const auto& haystack_ = vectorArgument.back();
   if( haystack_.is_string() == false ) 
   { 
      stringTemporary = haystack_.as_string();                                // convert to string if not string, this allows us to check for substrings in non-string values
      stringHaystack = stringTemporary;                                       // use string view for searching, this allows us to avoid unnecessary string copies
   }
   else { stringHaystack = haystack_.as_string_view(); }
  

   // ## check if haystack has any of the needles, check backwards since haystack is last argument and needles are all arguments before haystack
   for( size_t u = 0; u < vectorArgument.size() - 1; ++u )
   {
      const auto& needle_ = vectorArgument[u];
      if( needle_.is_string() == true )
      { 
         std::string_view s_ = needle_.as_string_view();                      // get string view of needle, this allows us to avoid unnecessary string copies
         if( stringHaystack.find(s_) != std::string_view::npos )
         {
            *pvalueResult = true;
            return { true, "" };
         }
      }
      else
      {
         auto stringNeedle = needle_.as_string();                             // get string of needle
         if( stringHaystack.find(stringNeedle) != std::string_view::npos )
         {
            *pvalueResult = true;
            return { true, "" };
         } 
      }
   }

   *pvalueResult = false;
   return { true, "" };
}

/// Check if word (needle) is not contained in text (haystack).
std::pair<bool, std::string> missing_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 1);
   const auto& haystack_ = vectorArgument[1];
   const auto& needle_ = vectorArgument[0];
   if( haystack_.is_string() && needle_.is_string() )
   {
      auto text_ = haystack_.as_string_view();
      auto word_ = needle_.as_string_view();
      *pvalueResult = (text_.find(word_) == std::string_view::npos);
      return { true, "" };
   }
   return { false, "missing_g - Invalid argument type" };
}

/// Check if text (haystack) starts with prefix (start).
std::pair<bool, std::string> starts_with_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 1);
   const auto& haystack_ = vectorArgument[1];
   const auto& prefix_ = vectorArgument[0];
   if( haystack_.is_string() && prefix_.is_string() )
   {
      auto text_ = haystack_.as_string_view();
      auto start_ = prefix_.as_string_view();
      *pvalueResult = (text_.substr(0, start_.size()) == start_);
      return { true, "" };
   }
   return { false, "starts_with_g - Invalid argument type" };
}

/// Check if text (haystack) ends with suffix (end).
std::pair<bool, std::string> ends_with_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 1);
   const auto& haystack_ = vectorArgument[1];
   const auto& suffix_ = vectorArgument[0];
   if( haystack_.is_string() && suffix_.is_string() )
   {
      auto text_ = haystack_.as_string_view();
      auto end_ = suffix_.as_string_view();
      if (end_.size() > text_.size())
      {
         *pvalueResult = false;
      }
      else
      {
         *pvalueResult = (text_.substr(text_.size() - end_.size(), end_.size()) == end_);
      }
      return { true, "" };
   }
   return { false, "ends_with_g - Invalid argument type" };
}

// Helper function to extract tags from a string
// A tag consists of alphanumeric characters, hyphens, and underscores.
// Returns a vector of strings, where each string is a tag.
std::vector<std::string> extract_tags(std::string_view text) 
{
   std::vector<std::string> vectorTag;
   std::string stringTag;

   for(char c : text) 
   {
      if( std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' ) { stringTag += c;} 
      else 
      {
         if( stringTag.empty() == false) 
         {
            vectorTag.push_back(stringTag);
            stringTag.clear();
         }
      }
   }

   if(stringTag.empty() == false) { vectorTag.push_back(stringTag); }
   return vectorTag;
}

/// Trim whitespace from both ends of string
std::pair<bool, std::string> trim_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];
   if( v_.is_string() == false ) 
   { 
      if( v_.is_null() == true ) 
      {
         *pvalueResult = v_;
         return { true, "" };
      }
      return {false, "trim_g - Invalid argument type"}; 
   }

   auto stringText = v_.as_string_view();
   size_t uStart = 0;
   size_t uEnd = stringText.length();
   
   while( uStart < uEnd && std::isspace(static_cast<unsigned char>(stringText[uStart])) ) { ++uStart; }
   while( uEnd > uStart && std::isspace(static_cast<unsigned char>(stringText[uEnd - 1])) ) { --uEnd; }
   
   *pvalueResult = std::string(stringText.substr(uStart, uEnd - uStart));
   return { true, "" };
}

/// Trim whitespace from left side of string
std::pair<bool, std::string> ltrim_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];
   if( v_.is_string() == false ) 
   { 
      if( v_.is_null() == true ) 
      {
         *pvalueResult = v_;
         return { true, "" };
      }
      return {false, "ltrim_g - Invalid argument type"}; 
   }

   auto stringText = v_.as_string_view();
   size_t uStart = 0;
   
   while( uStart < stringText.length() && std::isspace(static_cast<unsigned char>(stringText[uStart])) ) { ++uStart; }
   
   *pvalueResult = std::string(stringText.substr(uStart));
   return { true, "" };
}

/// Trim whitespace from right side of string
std::pair<bool, std::string> rtrim_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];
   if( v_.is_string() == false ) 
   { 
      if( v_.is_null() == true ) 
      {
         *pvalueResult = v_;
         return { true, "" };
      }
      return {false, "rtrim_g - Invalid argument type"}; 
   }

   auto stringText = v_.as_string_view();
   size_t uEnd = stringText.length();
   
   while( uEnd > 0 && std::isspace(static_cast<unsigned char>(stringText[uEnd - 1])) ) { --uEnd; }
   
   *pvalueResult = std::string(stringText.substr(0, uEnd));
   return { true, "" };
}

/// Extract substring from text starting at position with given length
std::pair<bool, std::string> substring_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 2);
   const auto& text_ = vectorArgument[2];
   const auto& start_ = vectorArgument[1];
   const auto& length_ = vectorArgument[0];
   
   if( text_.is_string() && start_.is_integer() && length_.is_integer() )
   {
      auto stringText = text_.as_string_view();
      auto uStart = static_cast<size_t>(std::max(static_cast<int64_t>(0), start_.as_integer()));
      auto uLength = static_cast<size_t>(std::max(static_cast<int64_t>(0), length_.as_integer()));
      
      if( uStart >= stringText.length() )
      {
         *pvalueResult = std::string("");
      }
      else
      {
         *pvalueResult = std::string(stringText.substr(uStart, uLength));
      }
      return { true, "" };
   }
   return { false, "substring_g - Invalid argument type" };
}

/// Replace all occurrences of search string with replacement string
std::pair<bool, std::string> replace_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 2);
   const auto& text_ = vectorArgument[2];
   const auto& search_ = vectorArgument[1];
   const auto& replace_ = vectorArgument[0];
   
   if( text_.is_string() && search_.is_string() && replace_.is_string() )
   {
      std::string stringResult = text_.as_string();
      auto stringSearch = search_.as_string_view();
      auto stringReplace = replace_.as_string_view();
      
      if( stringSearch.empty() == true )
      {
         *pvalueResult = stringResult;
         return { true, "" };
      }
      
      size_t uPosition = 0;
      while( (uPosition = stringResult.find(stringSearch, uPosition)) != std::string::npos )
      {
         stringResult.replace(uPosition, stringSearch.length(), stringReplace);
         uPosition += stringReplace.length();
      }
      
      *pvalueResult = stringResult;
      return { true, "" };
   }
   return { false, "replace_g - Invalid argument type" };
}

/// Reverse the characters in a string
std::pair<bool, std::string> reverse_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];
   if( v_.is_string() == false ) 
   { 
      if( v_.is_null() == true ) 
      {
         *pvalueResult = v_;
         return { true, "" };
      }
      return {false, "reverse_g - Invalid argument type"}; 
   }

   std::string stringResult = v_.as_string();
   std::reverse(stringResult.begin(), stringResult.end());
   
   *pvalueResult = stringResult;
   return { true, "" };
}

/// Repeat string N times
std::pair<bool, std::string> repeat_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 1);
   const auto& text_ = vectorArgument[1];
   const auto& count_ = vectorArgument[0];
   
   if( text_.is_string() && count_.is_integer() )
   {
      auto stringText = text_.as_string();
      auto iCount = count_.as_integer();
      
      if( iCount < 0 )
      {
         return { false, "repeat_g - Count cannot be negative" };
      }
      
      std::string stringResult;
      stringResult.reserve(stringText.length() * static_cast<size_t>(iCount));
      
      for( int64_t i = 0; i < iCount; ++i )
      {
         stringResult += stringText;
      }
      
      *pvalueResult = stringResult;
      return { true, "" };
   }
   return { false, "repeat_g - Invalid argument type" };
}

/// Check if string represents a numeric value
std::pair<bool, std::string> is_numeric_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];
   
   if( v_.is_string() == false ) { *pvalueResult = false; return { true, "" }; }

   auto stringText = v_.as_string_view();
   if( stringText.empty() == true ) { *pvalueResult = false; return { true, "" }; }
   
   size_t uPos = 0;
   if( stringText[0] == '-' || stringText[0] == '+' ) { ++uPos; }
   
   bool bHasDigit = false;
   bool bHasDot = false;
   
   for( ; uPos < stringText.length(); ++uPos )
   {
      if( std::isdigit(static_cast<unsigned char>(stringText[uPos])) )
      {
         bHasDigit = true;
      }
      else if( stringText[uPos] == '.' && bHasDot == false )
      {
         bHasDot = true;
      }
      else
      {
         *pvalueResult = false;
         return { true, "" };
      }
   }
   
   *pvalueResult = bHasDigit;
   return { true, "" };
}

/// Check if string contains only alphabetic characters
std::pair<bool, std::string> is_alpha_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];
   
   if( v_.is_string() == false ) { *pvalueResult = false; return { true, "" }; }

   auto stringText = v_.as_string_view();
   if( stringText.empty() == true ) { *pvalueResult = false; return { true, "" }; }
   
   for( char i : stringText )
   {
      if( std::isalpha(static_cast<unsigned char>(i)) == false )
      {
         *pvalueResult = false;
         return { true, "" };
      }
   }
   
   *pvalueResult = true;
   return { true, "" };
}

/// Check if string is empty or contains only whitespace
std::pair<bool, std::string> is_empty_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& v_ = vectorArgument[0];
   
   if( v_.is_null() == true ) { *pvalueResult = true; return { true, "" }; }
   
   if( v_.is_string() == false ) { *pvalueResult = false; return { true, "" }; }

   auto stringText = v_.as_string_view();
   if( stringText.empty() == true ) { *pvalueResult = true; return { true, "" }; }
   
   for( char c : stringText )
   {
      if( std::isspace(static_cast<unsigned char>(c)) == false )
      {
         *pvalueResult = false;
         return { true, "" };
      }
   }
   
   *pvalueResult = true;
   return { true, "" };
}

/// Get character at specific position in string
std::pair<bool, std::string> char_at_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 1);
   const auto& text_ = vectorArgument[1];
   const auto& position_ = vectorArgument[0];
   
   if( text_.is_string() && position_.is_integer() )
   {
      auto stringText = text_.as_string_view();
      auto iPosition = position_.as_integer();
      
      if( iPosition < 0 || static_cast<size_t>(iPosition) >= stringText.length() )
      {
         *pvalueResult = std::string("");
      }
      else
      {
         *pvalueResult = std::string(1, stringText[static_cast<size_t>(iPosition)]);
      }
      return { true, "" };
   }
   return { false, "char_at_g - Invalid argument type" };
}

/// Get N characters from left side of string
std::pair<bool, std::string> left_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 1);
   const auto& text_ = vectorArgument[1];
   const auto& count_ = vectorArgument[0];
   
   if( text_.is_string() && count_.is_integer() )
   {
      auto stringText = text_.as_string_view();
      auto iCount = static_cast<size_t>(std::max(static_cast<int64_t>(0), count_.as_integer()));
      
      *pvalueResult = std::string(stringText.substr(0, std::min(iCount, stringText.length())));
      return { true, "" };
   }
   return { false, "left_g - Invalid argument type" };
}

/// Get N characters from right side of string
std::pair<bool, std::string> right_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 1);
   const auto& text_ = vectorArgument[1];
   const auto& count_ = vectorArgument[0];
   
   if( text_.is_string() && count_.is_integer() )
   {
      auto stringText = text_.as_string_view();
      auto iCount = static_cast<size_t>(std::max(static_cast<int64_t>(0), count_.as_integer()));
      
      if( iCount >= stringText.length() )
      {
         *pvalueResult = std::string(stringText);
      }
      else
      {
         *pvalueResult = std::string(stringText.substr(stringText.length() - iCount, iCount));
      }
      return { true, "" };
   }
   return { false, "right_g - Invalid argument type" };
}

/// Extract substring 
std::pair<bool, std::string> mid_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 2);
   const auto& text_ = vectorArgument[2];
   const auto& start_ = vectorArgument[1];
   const auto& length_ = vectorArgument[0];
   
   if( text_.is_string() && start_.is_integer() && length_.is_integer() )
   {
      auto stringText = text_.as_string_view();
      auto iStart = start_.as_integer();
      auto iLength = length_.as_integer();
      
      if( iStart < 0 || iLength < 0 ) { *pvalueResult = std::string(""); }
      else
      {
         auto uStart = static_cast<size_t>(iStart);
         auto uLength = static_cast<size_t>(iLength);
         
         if( uStart >= stringText.length() ) { *pvalueResult = std::string(""); }
         else { *pvalueResult = std::string(stringText.substr(uStart, uLength)); }
      }
      return { true, "" };
   }
   return { false, "mid_g - Invalid argument type" };
}

namespace detail
{

   // Helper function to extract tags from a string_view
   // A tag consists of alphanumeric characters, hyphens, and underscores.
   // Returns a vector of string_views, where each string_view refers to a tag
   // within the original 'text' string_view.
   //
   // IMPORTANT: The returned std::vector<std::string_view> is only valid as long
   // as the original 'text' string_view (and its underlying string data) remains
   // alive and unchanged.
   std::vector<std::string_view> read_tags(std::string_view stringText)
   {
      std::vector<std::string_view> vectorTagView;
      size_t uTagStart = std::string_view::npos; // Sentinel value to indicate no tag currently being tracked

      for(size_t u = 0; u < stringText.length(); ++u)
      {
         char iCharacter = stringText[u];

         if (std::isalnum(static_cast<unsigned char>(iCharacter)) || iCharacter == '-' || iCharacter == '_')
         {
            // If we are not currently tracking a tag, start one
            if (uTagStart == std::string_view::npos)
            {
               uTagStart = u;
            }
         }
         else // Non-tag character (delimiter)
         {
            // If a tag was being tracked, add it to the vector
            if (uTagStart != std::string_view::npos)
            {
               vectorTagView.push_back(stringText.substr(uTagStart, u - uTagStart));
               uTagStart = std::string_view::npos; // Reset tag tracking
            }
         }
      }

      // After the loop, check if there's an unfinished tag at the end of the string
      if (uTagStart != std::string_view::npos)
      {
         vectorTagView.push_back(stringText.substr(uTagStart));
      }

      return vectorTagView;
   }
}

/// Check if tag (needle) is contained in the tags of text (haystack).
std::pair<bool, std::string> has_tag_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 1);
   const auto& tag_ = vectorArgument[0];
   const auto& text_ = vectorArgument[1];
   if( text_.is_string() && tag_.is_string() )
   {
      auto stringText = text_.as_string_view();
      auto stringTag = tag_.as_string_view();
      auto vectorText = detail::read_tags(stringText);
      auto vectorTags = detail::read_tags(stringTag);
      for(const auto& tagText : vectorText)
      {
         for( const auto& tag_ : vectorTags )
         {
            if(tagText == tag_)
            {
               *pvalueResult = true;
               return { true, "" };
            }
         }
      }

      *pvalueResult = false;
      return { true, "" };
   }
   else if( (text_.is_null() == true) || (tag_.is_null() == true) )
   {
      *pvalueResult = false;
      return { true, "" };
   }
   return { false, "has_tag_g - Invalid argument type" };
}

/// Format IP address as hex string, optionally truncating to specified size (number of characters)
std::pair<bool, std::string> ip_format_g( std::span<const value> vectorArgument, value* pvalueResult )
{                                                                                                  assert(vectorArgument.size() > 2);
   const auto& ip_ = vectorArgument[2];
   const auto& format_ = vectorArgument[1];
   const auto& size_ = vectorArgument[0];

   if( ip_.is_string() && format_.is_string() && size_.is_integer() )
   {
      auto stringIP = ip_.as_string_view();
      auto stringFormat = format_.as_string_view();
      auto iSize = size_.as_integer();

      std::string stringResult = gd::math::string::ip_format( stringIP, stringFormat, static_cast<unsigned>(iSize) );

      *pvalueResult = stringResult;
      return { true, "" };
   }

   return { false, "ip_format - Invalid argument type" };
}

/// Validate if string is a valid IP address, returns formatted IP if valid, otherwise returns empty string
std::pair<bool, std::string> ip_validate_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert( vectorArgument.size() > 0 );
   const auto& ip_ = vectorArgument[0];
   if( ip_.is_string() )
   {
      auto stringIP = ip_.as_string_view();
      *pvalueResult = gd::math::string::ip_validate( stringIP );
      return { true, "" };
   }
   return { false, "ip_validate - Invalid argument type" }; 
}

/// Join multiple values into a single string with a specified delimiter (last argument is the delimiter)
std::pair<bool, std::string> join_g( std::span<const value> vectorArgument, value* pvalueResult )
{                                                                                                  assert( vectorArgument.size() > 0 );
   if( vectorArgument.size() < 2 ) return { false, "join_g requires at least 2 arguments" };

   const auto& delimiter_ = vectorArgument.back();
   std::string stringDelimiter;

   if( delimiter_.is_string() == true ) stringDelimiter = delimiter_.as_string();

   std::string stringResult;

   // ## arguments are reversed so go from last to first, skip last argument since it's the delimiter

   for( size_t u = vectorArgument.size() - 1; u > 0; --u )
   {
      const auto& v_ = vectorArgument[u - 1];
      std::string stringValue;
      if( v_.is_string() ) { stringValue = v_.as_string(); }
      else if( v_.is_integer() ) { stringValue = std::to_string( v_.as_integer() ); }
      else if( v_.is_double() ) { stringValue = std::to_string( v_.as_double() ); }
      else if( v_.is_bool() ) { stringValue = v_.as_bool() ? "true" : "false"; }
      else if( v_.is_null() ) { stringValue = "null"; }
      else { return { false, "join_g - Invalid argument type" }; }
    
      if( u < vectorArgument.size() - 1 ) { stringResult += stringDelimiter; }

      stringResult += stringValue;
   }

   *pvalueResult = stringResult;
   return { true, "" };
}

/// Returns a comma-separated list of unique tags from text.
std::pair<bool, std::string> list_tags_g(std::span<const value> vectorArgument, value* pvalueResult)
{                                                                                                  assert(vectorArgument.size() > 0);
   const auto& text_ = vectorArgument[0];
   if( text_.is_string() )
   {
      auto stringText = text_.as_string_view();
      auto vectorTags = detail::read_tags(stringText);
      if(vectorTags.empty() == true) { *pvalueResult = std::string(""); return { true, "" }; }
      std::sort(vectorTags.begin(), vectorTags.end());
      auto it = std::unique(vectorTags.begin(), vectorTags.end());
      vectorTags.erase(it, vectorTags.end());
      std::string stringResult;
      for(size_t i = 0; i < vectorTags.size(); ++i)
      {
         if(i > 0) stringResult += ",";
         stringResult += std::string(vectorTags[i]);
      }
      *pvalueResult = stringResult;
      return { true, "" };
   }
   return { false, "list_tags_g - Invalid argument type" };
}



_GD_EXPRESSION_END
