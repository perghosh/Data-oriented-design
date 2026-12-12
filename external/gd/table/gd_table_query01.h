// @FILE [tag: table, query] [description: Generic inclusive range and exact match queries for table row data] [type: header] [name: gd_table_query.h]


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

   /** ------------------------------------------------------------------------- get_table
 * @brief Gets the table held by a table object, table pointer, or table adapter.
 * @tparam TABLE table, pointer to table, or adapter type.
 * @param table_ table object, table pointer, or adapter to inspect.
 * @return The table object itself, the table pointed to, or the table referenced by an adapter.
 */
template<typename TABLE>
decltype(auto) get_table( const TABLE& table_ )
{
   if constexpr( std::is_pointer_v<TABLE> ) return *table_;
   else if constexpr( requires { table_.get_row_count(); } ) return table_;
   else
   {                                                                                               assert( table_.m_ptable != nullptr );
      return *table_.m_ptable;
   }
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

/** --------------------------------------------------------------------------- is_equal
 * @brief Checks exact equality of one table row cell against a value.
 * @tparam TABLE table type.
 * @param table_ table to inspect.
 * @param uRow row to inspect.
 * @param uColumn column to inspect.
 * @param variantviewValue value to compare against.
 * @return `true` if the row value is equal to the given value.
 */
template<typename TABLE>
bool is_equal( const TABLE& table_, uint64_t uRow, unsigned uColumn, const gd::variant_view& variantviewValue )
{
   return table_.cell_get_variant_view( uRow, uColumn ) == variantviewValue;
}

/** --------------------------------------------------------------------------- is_any_of
 * @brief Checks whether one table row cell equals any value in a list of values.
 * @tparam TABLE table type.
 * @param table_ table to inspect.
 * @param uRow row to inspect.
 * @param uColumn column to inspect.
 * @param vectorValue list of values to compare against; an empty list matches no value.
 * @return `true` if the row value is equal to one of the given values.
 */
template<typename TABLE>
bool is_any_of( const TABLE& table_, uint64_t uRow, unsigned uColumn, const std::vector<gd::variant_view>& vectorValue )
{
   auto variantviewCell = table_.cell_get_variant_view( uRow, uColumn );
   for( const auto& variantviewItem : vectorValue )
   {
      if( variantviewCell == variantviewItem ) return true;
   }

   return false;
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
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                            assert( uColumn != (unsigned)-1 );
   return find_between( table_, uColumn, vectorRow, variantviewBegin, variantviewEnd );
}

/** --------------------------------------------------------------------------- find_equal
 * @brief Finds all rows whose column value is equal to a value in an unsorted table.
 * @tparam TABLE table, table pointer, or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param variantviewValue value to search for.
 * @return Row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_equal( table, 0, 42 );        // column 0 is 42
 * auto vectorRow = gd::table::query::find_equal( pTable, "name", "a" ); // named column, table pointer
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_equal( const TABLE& table_, unsigned uColumn, const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );                                  assert( uColumn < tableQuery.get_column_count() );
   std::vector<uint64_t> vectorRow;
   for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ )
   {
      if( detail::is_equal( tableQuery, uRow, uColumn, variantviewValue ) == true )
      {
         vectorRow.push_back( uRow );
      }
   }

   return vectorRow;
}

/** --------------------------------------------------------------------------- find_equal
 * @brief Finds all rows whose named column value is equal to a value in an unsorted table.
 * @tparam TABLE table, table pointer, or aggregate adapter type.
 * @param table_ table to inspect.
 * @param stringColumn column name to inspect.
 * @param variantviewValue value to search for.
 * @return Row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_equal( const TABLE& table_, std::string_view stringColumn, const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                            assert( uColumn != (unsigned)-1 );
   return find_equal( table_, uColumn, variantviewValue );
}

/** --------------------------------------------------------------------------- find_in
 * @brief Finds all rows whose column value matches any value in a list of values in an unsorted table.
 * @tparam TABLE table, table pointer, or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param vectorValue list of values to search for; an empty list finds no rows.
 * @return Row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_in( table, 0, { 1, 2, 3 } );        // column 0 is 1 or 2 or 3
 * auto vectorRow = gd::table::query::find_in( pTable, "name", vectorName );   // named column, table pointer
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_in( const TABLE& table_, unsigned uColumn, const std::vector<gd::variant_view>& vectorValue )
{
   const auto& tableQuery = detail::get_table( table_ );                                  assert( uColumn < tableQuery.get_column_count() );
   std::vector<uint64_t> vectorRow;
   for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ )
   {
      if( detail::is_any_of( tableQuery, uRow, uColumn, vectorValue ) == true )
      {
         vectorRow.push_back( uRow );
      }
   }

   return vectorRow;
}

/** --------------------------------------------------------------------------- find_in
 * @brief Finds all rows whose named column value matches any value in a list of values in an unsorted table.
 * @tparam TABLE table, table pointer, or aggregate adapter type.
 * @param table_ table to inspect.
 * @param stringColumn column name to inspect.
 * @param vectorValue list of values to search for; an empty list finds no rows.
 * @return Row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_in( const TABLE& table_, std::string_view stringColumn, const std::vector<gd::variant_view>& vectorValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                            assert( uColumn != (unsigned)-1 );
   return find_in( table_, uColumn, vectorValue );
}

/** --------------------------------------------------------------------------- find_in
 * @brief Finds all rows that match one or more values for each of several columns; a row matches when its value in every listed column is contained in that column's list of values.
 * @tparam TABLE table, table pointer, or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorMatch list of (column, values) pairs; every column must match, an empty list finds all rows.
 * @return Row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_in( table, { { 0, { 1, 2 } }, { 1, { "a", "b" } } } );
 * // column 0 is 1 or 2, and column 1 is "a" or "b"
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_in( const TABLE& table_, const std::vector<std::pair<unsigned, std::vector<gd::variant_view>>>& vectorMatch )
{
   const auto& tableQuery = detail::get_table( table_ );
   for( const auto& pairMatch : vectorMatch )
   {
      assert( pairMatch.first < tableQuery.get_column_count() );
   }

   std::vector<uint64_t> vectorRow;
   for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ )
   {
      bool bMatch = true;
      for( const auto& pairMatch : vectorMatch )
      {
         if( detail::is_any_of( tableQuery, uRow, pairMatch.first, pairMatch.second ) == false )
         {
            bMatch = false;
            break;
         }
      }

      if( bMatch == true )
      {
         vectorRow.push_back( uRow );
      }
   }

   return vectorRow;
}

/** --------------------------------------------------------------------------- find_in
 * @brief Finds all rows that match one or more named columns with a list of values for each column.
 * @tparam TABLE table, table pointer, or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorMatch list of (column name, values) pairs; every column must match, an empty list finds all rows.
 * @return Row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_in( pTable, { { "type", { 1, 2 } }, { "name", { "a" } } } );
 * // column "type" is 1 or 2, and column "name" is "a"
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_in( const TABLE& table_, const std::vector<std::pair<std::string_view, std::vector<gd::variant_view>>>& vectorMatch )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<std::pair<unsigned, std::vector<gd::variant_view>>> vectorMatchIndex;
   vectorMatchIndex.reserve( vectorMatch.size() );
   for( const auto& pairMatch : vectorMatch )
   {
      unsigned uColumn = tableQuery.column_get_index( pairMatch.first );                         assert( uColumn != (unsigned)-1 );
      vectorMatchIndex.push_back( { uColumn, pairMatch.second } );
   }

   return find_in( table_, vectorMatchIndex );
}

/** --------------------------------------------------------------------------- find_match
 * @brief Finds all rows that match one value for each of several columns; a row matches when its value equals the given value in every listed column.
 * @tparam TABLE table, table pointer, or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorMatch list of (column, value) pairs; every column must match, an empty list finds all rows.
 * @return Row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_match( table, { { 0, 1 }, { 1, "a" } } );
 * // column 0 is 1, and column 1 is "a"
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_match( const TABLE& table_, const std::vector<std::pair<unsigned, gd::variant_view>>& vectorMatch )
{
   const auto& tableQuery = detail::get_table( table_ );
   for( const auto& pairMatch : vectorMatch )
   {
      assert( pairMatch.first < tableQuery.get_column_count() );
   }

   std::vector<uint64_t> vectorRow;
   for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ )
   {
      bool bMatch = true;
      for( const auto& pairMatch : vectorMatch )
      {
         if( detail::is_equal( tableQuery, uRow, pairMatch.first, pairMatch.second ) == false )
         {
            bMatch = false;
            break;
         }
      }

      if( bMatch == true )
      {
         vectorRow.push_back( uRow );
      }
   }

   return vectorRow;
}

/** --------------------------------------------------------------------------- find_match
 * @brief Finds all rows that match one named column value for each of several columns.
 * @tparam TABLE table, table pointer, or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorMatch list of (column name, value) pairs; every column must match, an empty list finds all rows.
 * @return Row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_match( pTable, { { "type", 1 }, { "name", "a" } } );
 * // column "type" is 1, and column "name" is "a"
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_match( const TABLE& table_, const std::vector<std::pair<std::string_view, gd::variant_view>>& vectorMatch )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<std::pair<unsigned, gd::variant_view>> vectorMatchIndex;
   vectorMatchIndex.reserve( vectorMatch.size() );
   for( const auto& pairMatch : vectorMatch )
   {
      unsigned uColumn = tableQuery.column_get_index( pairMatch.first );                         assert( uColumn != (unsigned)-1 );
      vectorMatchIndex.push_back( { uColumn, pairMatch.second } );
   }

   return find_match( table_, vectorMatchIndex );
}

}

_GD_TABLE_END
