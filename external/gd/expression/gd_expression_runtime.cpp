// @FILE [tag: expression, runtime] [description: Implementation of expression runtime functionality] [name: gd_expression_runtime.cpp] [type: source]
#include <cstring>

#include "gd_expression_runtime.h"

_GD_EXPRESSION_BEGIN



/// @brief find method by name, returns pointer to method or nullptr if not found
const method* runtime::find_method(const std::string_view& stringName) const 
{
   return find_method(stringName, static_cast<uint32_t*>(nullptr));
}
 
/// @brief find method by name in the default group (group 0)
/// @param puLocation if not null it receives the location of the method, group << 16 | position in group (group is 0 here)
const method* runtime::find_method(const std::string_view& stringName, uint32_t* puLocation) const
{
   if( m_vectorMethod.empty() == true || stringName.empty() == true ) return nullptr;
 
   const auto& tupleMethod_ = m_vectorMethod[0];
   const method* pmethodBegin = std::get<1>(tupleMethod_);
   const method* pmethodEnd = pmethodBegin + std::get<0>(tupleMethod_);
   const method* pmethodFind = std::lower_bound(pmethodBegin, pmethodEnd, stringName );
   if( pmethodFind == pmethodEnd || ( *pmethodFind == stringName ) == false ) return nullptr; // lower_bound gives the first name that is not less, it must be the same name
 
   if( puLocation != nullptr ) *puLocation = static_cast<uint32_t>( pmethodFind - pmethodBegin );
   return pmethodFind;
}
 
/** ---------------------------------------------------------------------------
 * @brief Finds a method by name within a specified namespace
 *
 * @param stringName The fully qualified method name, expected format "namespace::method"
 * @return const method* Pointer to the found method, or nullptr if no match is found
 * 
 * @note The function searches through m_vectorMethod (starting from the second element, the first
 * is the default group). A group matches when the name starts with "namespace::", then the method is
 * searched in that group with binary search.
*/
const method* runtime::find_method(const std::string_view& stringName, tag_namespace) const 
{
   return find_method( stringName, tag_namespace{}, static_cast<uint32_t*>(nullptr) );
}
 

/// @brief find method in a namespace group, puLocation (if not null) receives group << 16 | position in group
const method* runtime::find_method(const std::string_view& stringName, tag_namespace, uint32_t* puLocation) const
{
   for(size_t uGroup = 1; uGroup < m_vectorMethod.size(); ++uGroup)
   {
      const auto& tupleMethod_ = m_vectorMethod[uGroup];
      const std::string& stringNamespace = std::get<2>(tupleMethod_);
      const size_t uPrefix = stringNamespace.length() + 2;                    // length of "namespace::"

      // ## name must be "namespace::method", check length and prefix before touching the name
      if(stringName.length() <= uPrefix) continue;
      if(stringName.substr(0, stringNamespace.length()) != stringNamespace) continue;
      if(stringName[stringNamespace.length()] != ':' || stringName[stringNamespace.length() + 1] != ':') continue;

      const std::string_view stringMethod = stringName.substr(uPrefix);       // method name after the namespace
      const method* pmethodBegin = std::get<1>(tupleMethod_);
      const method* pmethodEnd = pmethodBegin + std::get<0>(tupleMethod_);
      const method* pmethodFind = std::lower_bound(pmethodBegin, pmethodEnd, stringMethod);
      if(pmethodFind != pmethodEnd && *pmethodFind == stringMethod)
      {
         if(puLocation != nullptr) *puLocation = (static_cast<uint32_t>(uGroup) << 16) | static_cast<uint32_t>(pmethodFind - pmethodBegin);
         return pmethodFind;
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
