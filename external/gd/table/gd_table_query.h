// @FILE [tag: table, query] [description: Generic inclusive range queries for table row data, template methods for table classes] [type: header] [name: gd_table_query.h]


#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "../gd_table.h"
#include "../gd_types.h"
#include "../gd_variant_view.h"


#ifndef _GD_TABLE_BEGIN
#define _GD_TABLE_BEGIN namespace gd { namespace table {
#define _GD_TABLE_END } }
#endif

_GD_TABLE_BEGIN

namespace query {

namespace detail {

/** -------------------------------------------------------------------------- get_table
 * @brief Gets the table held by a table object or table adapter.
 * @tparam TABLE table or adapter type.
 * @param table_ table object to inspect.
 * @return The table object itself or the table referenced by an adapter.
 */
template<typename TABLE>
decltype(auto) get_table( const TABLE& table_ )
{
   if constexpr( requires { table_.get_row_count(); } ) return table_;
   else
   {
      assert( table_.m_ptable != nullptr );
      return *table_.m_ptable;
   }
}

template<typename TABLE>
const TABLE& get_table( const TABLE* ptable )
{
   assert( ptable != nullptr );
   return *ptable;
}

/** --------------------------------------------------------------------------- is_between
 * @brief Checks an inclusive value range for one table row.
 * @tparam TABLE table type.
 * @param table_ table to inspect.
 * @param uRow row to inspect.
 * @param uColumn column to inspect.
 * @param variantviewBegin lower inclusive value.
 * @param variantviewEnd upper inclusive value.
 * @return `true` if the row value is inside the range.
 */
template<typename TABLE>
bool is_between( const TABLE& table_, uint64_t uRow, unsigned uColumn,
                 const gd::variant_view& variantviewBegin, const gd::variant_view& variantviewEnd )
{
   if( table_.is_null() == true && table_.cell_is_null( uRow, uColumn ) == true ) return false;
   auto variantviewValue = table_.cell_get_variant_view( uRow, uColumn );
   return ( variantviewValue < variantviewEnd || variantviewValue == variantviewEnd ) &&
          ( variantviewBegin < variantviewValue || variantviewBegin == variantviewValue );
}

/** --------------------------------------------------------------------------- is_exact
 * @brief Checks one exact cell value.
 * @tparam TABLE table type.
 * @param table_ table to inspect.
 * @param uRow row to inspect.
 * @param uColumn column to inspect.
 * @param variantviewValue expected value.
 * @return `true` if the cell is equal to the value.
 */
template<typename TABLE>
bool is_exact( const TABLE& table_, uint64_t uRow, unsigned uColumn,
               const gd::variant_view& variantviewValue )
{
   auto variantviewCell = table_.cell_get_variant_view( uRow, uColumn );
   return variantviewCell == variantviewValue;
}

/** --------------------------------------------------------------------------- lower_bound_ascending
 * @brief Finds the first row at or above a value in ascending order.
 * @tparam TABLE table type.
 * @param table_ sorted table to inspect.
 * @param uColumn sorted column.
 * @param uBegin first row in the search interval.
 * @param uEnd one-past-the-last row in the search interval.
 * @param variantviewValue lower bound value.
 * @return The first row whose value is not less than the bound.
 */
template<typename TABLE>
uint64_t lower_bound_ascending( const TABLE& table_, unsigned uColumn, uint64_t uBegin, uint64_t uEnd,
                                const gd::variant_view& variantviewValue )
{
   while( uBegin < uEnd )
   {
      uint64_t uMiddle = uBegin + ( uEnd - uBegin ) / 2;
      auto variantviewMiddle = table_.cell_get_variant_view( uMiddle, uColumn );
      if( variantviewMiddle < variantviewValue ) uBegin = uMiddle + 1;
      else uEnd = uMiddle;
   }

   return uBegin;
}

/** --------------------------------------------------------------------------- upper_bound_ascending
 * @brief Finds the first row above a value in ascending order.
 * @tparam TABLE table type.
 * @param table_ sorted table to inspect.
 * @param uColumn sorted column.
 * @param uBegin first row in the search interval.
 * @param uEnd one-past-the-last row in the search interval.
 * @param variantviewValue upper bound value.
 * @return The first row whose value is greater than the bound.
 */
template<typename TABLE>
uint64_t upper_bound_ascending( const TABLE& table_, unsigned uColumn, uint64_t uBegin, uint64_t uEnd,
                                const gd::variant_view& variantviewValue )
{
   while( uBegin < uEnd )
   {
      uint64_t uMiddle = uBegin + ( uEnd - uBegin ) / 2;
      auto variantviewMiddle = table_.cell_get_variant_view( uMiddle, uColumn );
      if( variantviewValue < variantviewMiddle ) uEnd = uMiddle;
      else uBegin = uMiddle + 1;
   }

   return uBegin;
}

/** --------------------------------------------------------------------------- lower_bound_descending
 * @brief Finds the first row at or below a value in descending order.
 * @tparam TABLE table type.
 * @param table_ sorted table to inspect.
 * @param uColumn sorted column.
 * @param uBegin first row in the search interval.
 * @param uEnd one-past-the-last row in the search interval.
 * @param variantviewValue first inclusive bound value.
 * @return The first row whose value is not greater than the bound.
 */
template<typename TABLE>
uint64_t lower_bound_descending( const TABLE& table_, unsigned uColumn, uint64_t uBegin, uint64_t uEnd,
                                 const gd::variant_view& variantviewValue )
{
   while( uBegin < uEnd )
   {
      uint64_t uMiddle = uBegin + ( uEnd - uBegin ) / 2;
      auto variantviewMiddle = table_.cell_get_variant_view( uMiddle, uColumn );
      if( variantviewValue < variantviewMiddle ) uBegin = uMiddle + 1;
      else uEnd = uMiddle;
   }

   return uBegin;
}

/** --------------------------------------------------------------------------- upper_bound_descending
 * @brief Finds the first row below a value in descending order.
 * @tparam TABLE table type.
 * @param table_ sorted table to inspect.
 * @param uColumn sorted column.
 * @param uBegin first row in the search interval.
 * @param uEnd one-past-the-last row in the search interval.
 * @param variantviewValue last inclusive bound value.
 * @return The first row whose value is less than the bound.
 */
template<typename TABLE>
uint64_t upper_bound_descending( const TABLE& table_, unsigned uColumn, uint64_t uBegin, uint64_t uEnd,
                                 const gd::variant_view& variantviewValue )
{
   while( uBegin < uEnd )
   {
      uint64_t uMiddle = uBegin + ( uEnd - uBegin ) / 2;
      auto variantviewMiddle = table_.cell_get_variant_view( uMiddle, uColumn );
      if( variantviewMiddle < variantviewValue ) uEnd = uMiddle;
      else uBegin = uMiddle + 1;
   }

   return uBegin;
}

}

/** --------------------------------------------------------------------------- find_between
 * @brief Finds all rows whose column value is inside an inclusive range in an unsorted table.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param variantviewBegin lower inclusive value.
 * @param variantviewEnd upper inclusive value.
 * @return Row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_between( const TABLE& table_, unsigned uColumn,
                                    const gd::variant_view& variantviewBegin,
                                    const gd::variant_view& variantviewEnd )
{
   const auto& tableQuery = detail::get_table( table_ );                                  assert( uColumn < tableQuery.get_column_count() );
   std::vector<uint64_t> vectorRow;
   if( variantviewEnd < variantviewBegin ) return vectorRow;

   for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ )
   {
      if( detail::is_between( tableQuery, uRow, uColumn, variantviewBegin, variantviewEnd ) == true )
      {
         vectorRow.push_back( uRow );
      }
   }

   return vectorRow;
}

/** --------------------------------------------------------------------------- find_between
 * @brief Finds all rows whose named column value is inside an inclusive range in an unsorted table.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param stringColumn column name to inspect.
 * @param variantviewBegin lower inclusive value.
 * @param variantviewEnd upper inclusive value.
 * @return Row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_between( const TABLE& table_, std::string_view stringColumn,
                                    const gd::variant_view& variantviewBegin,
                                    const gd::variant_view& variantviewEnd )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                            assert( uColumn != (unsigned)-1 );
   return find_between( table_, uColumn, variantviewBegin, variantviewEnd );
}

/** --------------------------------------------------------------------------- find_between
 * @brief Finds an inclusive range in a column known to be sorted.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn sorted column to inspect.
 * @param variantviewBegin lower inclusive value.
 * @param variantviewEnd upper inclusive value.
 * @param bAscending whether the column is sorted in ascending order.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_between( const TABLE& table_, unsigned uColumn,
                                    const gd::variant_view& variantviewBegin,
                                    const gd::variant_view& variantviewEnd, bool bAscending )
{
   const auto& tableQuery = detail::get_table( table_ );                                  assert( uColumn < tableQuery.get_column_count() );
   std::vector<uint64_t> vectorRow;
   if( variantviewEnd < variantviewBegin ) return vectorRow;

   uint64_t uBegin = 0;
   uint64_t uEnd = 0;
   if( bAscending == true )
   {
      uBegin = detail::lower_bound_ascending( tableQuery, uColumn, 0, tableQuery.get_row_count(), variantviewBegin );
      uEnd = detail::upper_bound_ascending( tableQuery, uColumn, uBegin, tableQuery.get_row_count(), variantviewEnd );
   }
   else
   {
      uBegin = detail::lower_bound_descending( tableQuery, uColumn, 0, tableQuery.get_row_count(), variantviewEnd );
      uEnd = detail::upper_bound_descending( tableQuery, uColumn, uBegin, tableQuery.get_row_count(), variantviewBegin );
   }

   vectorRow.reserve( static_cast<std::size_t>( uEnd - uBegin ) );
   for( uint64_t uRow = uBegin; uRow < uEnd; uRow++ )
   {
      if( detail::is_between( tableQuery, uRow, uColumn, variantviewBegin, variantviewEnd ) == true )
      {
         vectorRow.push_back( uRow );
      }
   }

   return vectorRow;
}

/** --------------------------------------------------------------------------- find_between
 * @brief Finds an inclusive range in a named column known to be sorted.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param stringColumn sorted column name to inspect.
 * @param variantviewBegin lower inclusive value.
 * @param variantviewEnd upper inclusive value.
 * @param bAscending whether the column is sorted in ascending order.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_between( const TABLE& table_, std::string_view stringColumn,
                                    const gd::variant_view& variantviewBegin,
                                    const gd::variant_view& variantviewEnd, bool bAscending )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                                  assert( uColumn != (unsigned)-1 );
   return find_between( table_, uColumn, variantviewBegin, variantviewEnd, bAscending );
}

/** --------------------------------------------------------------------------- find_between
 * @brief Filters selected row indices by an inclusive column value range.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param vectorRow row indices to inspect.
 * @param variantviewBegin lower inclusive value.
 * @param variantviewEnd upper inclusive value.
 * @return Matching row indices in the same order as `vectorRow`.
 */
template<typename TABLE>
std::vector<uint64_t> find_between( const TABLE& table_, unsigned uColumn,
                                    const std::vector<uint64_t>& vectorRow,
                                    const gd::variant_view& variantviewBegin,
                                    const gd::variant_view& variantviewEnd )
{
   const auto& tableQuery = detail::get_table( table_ );                                        assert( uColumn < tableQuery.get_column_count() );
   std::vector<uint64_t> vectorResult;
   if( variantviewEnd < variantviewBegin ) return vectorResult;

   vectorResult.reserve( vectorRow.size() );
   for( uint64_t uRow : vectorRow )
   {                                                                                                assert( uRow < tableQuery.get_row_count() );
      if( detail::is_between( tableQuery, uRow, uColumn, variantviewBegin, variantviewEnd ) == true )
      {
         vectorResult.push_back( uRow );
      }
   }

   return vectorResult;
}

/** --------------------------------------------------------------------------- find_between
 * @brief Filters selected row indices by an inclusive named column value range.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param stringColumn column name to inspect.
 * @param vectorRow row indices to inspect.
 * @param variantviewBegin lower inclusive value.
 * @param variantviewEnd upper inclusive value.
 * @return Matching row indices in the same order as `vectorRow`.
 */
template<typename TABLE>
std::vector<uint64_t> find_between( const TABLE& table_, std::string_view stringColumn,
                                    const std::vector<uint64_t>& vectorRow,
                                    const gd::variant_view& variantviewBegin,
                                    const gd::variant_view& variantviewEnd )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                                 assert( uColumn != (unsigned)-1 );
   return find_between( table_, uColumn, vectorRow, variantviewBegin, variantviewEnd );
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Finds all rows whose column value equals a value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param variantviewValue exact value.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, unsigned uColumn,
                                  const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );                                           assert( uColumn < tableQuery.get_column_count() );
   std::vector<uint64_t> vectorRow;

   for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ )
   {
      if( detail::is_exact( tableQuery, uRow, uColumn, variantviewValue ) == true ) vectorRow.push_back( uRow );
   }

   return vectorRow;
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Finds all rows whose named column value equals a value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param stringColumn column name to inspect.
 * @param variantviewValue exact value.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, std::string_view stringColumn,
                                  const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                                 assert( uColumn != (unsigned)-1 );
   return find_exact( table_, uColumn, variantviewValue );
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Finds all rows whose column value matches one of several exact values.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param vectorValue exact values; duplicate values are allowed.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, unsigned uColumn,
                                  const std::vector<gd::variant_view>& vectorValue )
{
   const auto& tableQuery = detail::get_table( table_ );                                           assert( uColumn < tableQuery.get_column_count() );
   std::vector<uint64_t> vectorRow;

   for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ )
   {
      for( const gd::variant_view& variantviewValue : vectorValue )
      {
         if( detail::is_exact( tableQuery, uRow, uColumn, variantviewValue ) == true )
         {
            vectorRow.push_back( uRow );
            break;
         }
      }
   }

   return vectorRow;
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Finds all rows whose named column value matches one of several exact values.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param stringColumn column name to inspect.
 * @param vectorValue exact values.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, std::string_view stringColumn,
                                  const std::vector<gd::variant_view>& vectorValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                            assert( uColumn != (unsigned)-1 );
   return find_exact( table_, uColumn, vectorValue );
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Filters selected rows by one exact column value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param vectorRow row indices to inspect.
 * @param variantviewValue exact value.
 * @return Matching row indices in the same order as `vectorRow`.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, unsigned uColumn,
                                  const std::vector<uint64_t>& vectorRow,
                                  const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );                                           assert( uColumn < tableQuery.get_column_count() );
   std::vector<uint64_t> vectorResult;
   vectorResult.reserve( vectorRow.size() );

   for( uint64_t uRow : vectorRow )
   {                                                                                               assert( uRow < tableQuery.get_row_count() );
      if( detail::is_exact( tableQuery, uRow, uColumn, variantviewValue ) == true ) vectorResult.push_back( uRow );
   }

   return vectorResult;
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Finds rows matching one exact value for each selected column.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorColumn column indices.
 * @param vectorValue exact values, in the same order as `vectorColumn`.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_,
                                  const std::vector<unsigned>& vectorColumn,
                                  const std::vector<gd::variant_view>& vectorValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<uint64_t> vectorRow;
   if( vectorColumn.size() != vectorValue.size() ) return vectorRow;

   for( unsigned uColumn : vectorColumn ) assert( uColumn < tableQuery.get_column_count() );
   for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ )
   {
      bool bMatch = true;
      for( std::size_t uIndex = 0; uIndex < vectorColumn.size(); uIndex++ )
      {
         if( detail::is_exact( tableQuery, uRow, vectorColumn[uIndex], vectorValue[uIndex] ) == false )
         {
            bMatch = false;
            break;
         }
      }
      if( bMatch == true ) vectorRow.push_back( uRow );
   }

   return vectorRow;
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Finds rows matching one exact value for each named column.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorColumn named columns.
 * @param vectorValue exact values, in the same order as `vectorColumn`.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_,
                                  const std::vector<std::string_view>& vectorColumn,
                                  const std::vector<gd::variant_view>& vectorValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<uint64_t> vectorRow;
   if( vectorColumn.size() != vectorValue.size() ) return vectorRow;

   std::vector<unsigned> vectorColumnIndex;
   vectorColumnIndex.reserve( vectorColumn.size() );
   for( std::string_view stringColumn : vectorColumn )
   {
      unsigned uColumn = tableQuery.column_get_index( stringColumn );                            assert( uColumn != (unsigned)-1 );
      vectorColumnIndex.push_back( uColumn );
   }
   return find_exact( table_, vectorColumnIndex, vectorValue );
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Finds rows matching one of several values in every selected column.
 *
 * Within a column, values are ORed. Across columns, conditions are ANDed.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorColumnValue column indices and the exact values accepted for each column.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_,
                                  const std::vector<std::pair<unsigned, std::vector<gd::variant_view>>>& vectorColumnValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<uint64_t> vectorRow;

   for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ )
   {
      bool bMatch = true;
      for( const auto& pairColumnValue : vectorColumnValue )
      {
         unsigned uColumn = pairColumnValue.first;                                                  assert( uColumn < tableQuery.get_column_count() );
         bool bColumnMatch = false;
         for( const gd::variant_view& variantviewValue : pairColumnValue.second )
         {
            if( detail::is_exact( tableQuery, uRow, uColumn, variantviewValue ) == true )
            {
               bColumnMatch = true;
               break;
            }
         }
         if( bColumnMatch == false )
         {
            bMatch = false;
            break;
         }
      }
      if( bMatch == true ) vectorRow.push_back( uRow );
   }

   return vectorRow;
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Finds rows matching one of several values in every named column.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorColumnValue named columns and accepted exact values.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_,
                                  const std::vector<std::pair<std::string_view, std::vector<gd::variant_view>>>& vectorColumnValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<std::pair<unsigned, std::vector<gd::variant_view>>> vectorIndexValue;
   vectorIndexValue.reserve( vectorColumnValue.size() );

   for( const auto& pairColumnValue : vectorColumnValue )
   {
      unsigned uColumn = tableQuery.column_get_index( pairColumnValue.first );                            assert( uColumn != (unsigned)-1 );
      vectorIndexValue.emplace_back( uColumn, pairColumnValue.second );
   }
   return find_exact( table_, vectorIndexValue );
}

/** --------------------------------------------------------------------------- find_between pointer overload
 * @brief Dereferences a table or table-wrapper pointer before querying.
 */
template<typename TABLE, typename... ARGUMENT>
requires std::is_pointer_v<std::remove_cvref_t<TABLE>>
std::vector<uint64_t> find_between( TABLE&& table_, ARGUMENT&&... argument )
{
   assert( table_ != nullptr );
   return find_between( *table_, std::forward<ARGUMENT>( argument )... );
}

/** --------------------------------------------------------------------------- find_exact pointer overload
 * @brief Dereferences a table or table-wrapper pointer before querying.
 */
template<typename TABLE, typename... ARGUMENT>
requires std::is_pointer_v<std::remove_cvref_t<TABLE>>
std::vector<uint64_t> find_exact( TABLE&& table_, ARGUMENT&&... argument )
{
   assert( table_ != nullptr );
   return find_exact( *table_, std::forward<ARGUMENT>( argument )... );
}

}

_GD_TABLE_END
