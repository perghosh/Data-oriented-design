#include <cstring>

#include "gd_expression_runtime.h"

_GD_EXPRESSION_BEGIN


/// @brief find method by name, returns pointer to method or nullptr if not found
const method* runtime::find_method(const std::string_view& stringName) const 
{
   // Define a lambda for comparing the method name with the search string
   auto compare_ = [](const method* pmethod, const std::string_view& stringName) -> bool {
      bool bCompare = pmethod->name()[0] == stringName[0]; // compare first character
      if( bCompare == false ) return false; // if first character is not equal, return false
      return std::string_view(pmethod->name()) < stringName;
   };

   const auto& tupleMethod_ = m_vectorMethod[0];
   const method* pmethodBegin = std::get<1>(tupleMethod_);
   const method* pmethodEnd = pmethodBegin + std::get<0>(tupleMethod_);
   const method* pmethodFind = std::lower_bound(pmethodBegin, pmethodEnd, stringName );
   if( pmethodFind != pmethodEnd )
   {                                                                                               assert( pmethodFind->name() == stringName );
      return pmethodFind;
   }

   return nullptr; // Return nullptr if no match is found
}

/** ---------------------------------------------------------------------------
 * @brief Finds a method by name within a specified namespace
 *
 * @param stringName The fully qualified method name, expected format "namespace::method"
 * @param tag_namespace Namespace tag parameter (unused in function body)
 * @return const method* Pointer to the found method, or nullptr if no match is found
 * 
 * @note The function searches through m_vectorMethod (starting from the second element).
 * When match against namespace it tries to find the method within that namespace. It 
 * uses std::lower_bound with a custom comparator for lookup. 
*/
const method* runtime::find_method(const std::string_view& stringName, tag_namespace) const 
{
   // Define a lambda for comparing the method name with the search string
   auto compare_ = [](const method* pmethod, const std::string_view& stringName) -> bool {
      bool bCompare = pmethod->name()[0] == stringName[0]; // compare first character
      if( bCompare == false ) return false; // if first character is not equal, return false
      return std::string_view(pmethod->name()) < stringName;
      };

   for( auto it = m_vectorMethod.cbegin() + 1; it != m_vectorMethod.cend(); ++it )
   {
      const auto& stringNamespace = std::get<2>(*it);

      if( std::memcmp(stringNamespace.data(), stringName.data(), stringNamespace.length()) != 0 ) continue; // skip if namespace does not match

      // Get the method name after the namespace, name is in format "namespace::method"
      std::string_view stringMethod = stringName.substr(stringNamespace.length() + 2); // get method name after namespace
      const method* pmethodBegin = std::get<1>(*it);
      const method* pmethodEnd = pmethodBegin + std::get<0>(*it);
      const method* pmethodFind = std::lower_bound(pmethodBegin, pmethodEnd, stringMethod );
      if( pmethodFind != pmethodEnd )
      {                                                                                            //assert( stringName.find( pmethodFind->name() ) != std::string::npos );
         if( stringMethod == pmethodFind->name() ) return pmethodFind;
         return nullptr;
      }
   }

   return nullptr; // Return nullptr if no match is found
}


/// @brief find variable by name, returns index or -1 if not found
int runtime::find_variable(const std::string_view& stringName) const
{
   for( size_t u = 0; u < m_vectorVariable.size(); ++u )
   {
      if( m_vectorVariable[u].first == stringName ) return static_cast<int>(u);
   }
   return -1;
}

/// @brief get variable value by index
const value::variant_t& runtime::get_variable(size_t uIndex) const
{                                                                                                  assert(uIndex < m_vectorVariable.size());
   return m_vectorVariable[uIndex].second;
}

/// @brief get variable value by name, returns value or nullptr if not found
value::variant_t runtime::get_variable( std::string_view stringName ) const
{
   int iIndex = find_variable(stringName);
   if( iIndex >= 0 ) return get_variable(iIndex);
   return nullptr;
}

/// @brief find variable by name and get value, returns true if found and sets pvariant_ to the value, false if not found
bool runtime::find_value(const std::string_view& stringName, value::variant_t* pvariant_) 
{
   bool bFound = false; // if variable is found or not
   if( m_functionFind )                                                        // if function is set
   {
      bFound = m_functionFind(stringName, pvariant_);                          // call the function to get value externally
   }
   else
   {
      int iIndex = find_variable(stringName);                                   // find variable in vector, vector that stores variables in runtime
      if( iIndex >= 0 )
      {
         *pvariant_ = get_variable(iIndex);
         bFound = true;
      }
   }

   return bFound;
}

/// @brief validate method groups, returns true with empty string when every group is sorted by name,
/// otherwise false with a description of the first problem found
std::pair<bool, std::string> runtime::validate() const
{
   std::pair<bool, std::string> result_{ true, "" }; // result pair, true if valid, false if not valid

   for(size_t uGroup = 0; uGroup < m_vectorMethod.size(); ++uGroup)
   {
      const auto& tupleMethod_ = m_vectorMethod[uGroup]; // get the method group tuple
      const unsigned uCount = std::get<0>(tupleMethod_); // get the method count
      const method* pMethods = std::get<1>(tupleMethod_); // get the pointer to the first method in the group
      const std::string& stringNamespace = std::get<2>(tupleMethod_); //

      // ## check if the methods in the group are sorted by name and have no duplicates
      for(unsigned u = 1; result_.first == true && u < uCount; ++u)
      {
         const std::string_view stringPrevious(pMethods[u - 1].name());
         const std::string_view stringCurrent(pMethods[u].name());

         if(stringCurrent < stringPrevious) { result_ = { false, "group '" + stringNamespace + "' is not sorted: '" + std::string(stringPrevious) + "' (" + std::to_string(u - 1) + ") precedes '" + std::string(stringCurrent) + "' (" + std::to_string(u) + ")" }; }
         if(stringPrevious == stringCurrent) { result_ = { false, "group '" + stringNamespace + "' contains duplicate method '" + std::string(stringCurrent) + "' at index " + std::to_string(u) }; }
      }
   }

   return result_; // all method groups are sorted correctly
}

/// @brief dump the runtime variables as a string for debugging purposes 
std::string runtime::dump() const
{
   std::string stringResult;
   for( const auto& pair : m_vectorVariable )
   {
      if( !stringResult.empty() ) stringResult += ", ";
      stringResult += pair.first + " = " + value( pair.second ).as_string();
   }

   stringResult += '\n';

   return stringResult;
}


_GD_EXPRESSION_END
