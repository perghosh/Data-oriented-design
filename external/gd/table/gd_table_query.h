// @FILE [tag: table, query] [description: Generic inclusive range queries for table row data, template methods for table classes] [type: header] [name: gd_table_query.h]

/**
 * \file gd_table_query.h
 *
 * @brief Table query helpers for finding rows by ranges, exact values, value lists, or multiple column conditions.
 *
 * | Area | Main entry points | Purpose |
 * |------|-------------------|---------|
 * | Range queries | `find_between()` | Find or filter rows inside an inclusive value range, for unsorted or sorted columns. |
 * | Exact values | `find_equal()`, `find_exact()` | Match one value, several values, or a set of column/value conditions. |
 * | Sequence endpoints | `find_last_equal()` | Find the last contiguous row with the starting row's value in a selected direction. |
 * | Value lists | `find_in()` | Match one column against several values, or AND several per-column value lists. |
 * | Multi-column matches | `find_match()`, `find_exact(...vectorMatch...)` | Match every listed column/value condition across a row. |
 * | Column selection | Index overloads, name overloads | Query columns by numeric index or by string name. |
 * | Row filtering | Overloads with `vectorRow` | Apply a query to an existing set of row indices without losing their order. |
 * | Sorted searches | `find_between(..., bAscending)` | Use binary bounds for ascending or descending sorted columns. |
 * | Pointer access | Pointer overloads | Dereference table pointers and forward the same query overload set. |
 * | Internal helpers | `detail::get_table()`, `detail::is_between()`, `detail::is_exact()` | Resolve table adapters and evaluate individual range or exact matches. |
 * | Binary bounds | `detail::lower_bound_*()`, `detail::upper_bound_*()` | Locate range boundaries within ascending or descending columns. |
 *
 */

#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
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
bool is_between( const TABLE& table_, uint64_t uRow, unsigned uColumn, const gd::variant_view& variantviewBegin, const gd::variant_view& variantviewEnd )
{
   if( table_.is_null() == true && table_.cell_is_null( uRow, uColumn ) == true ) return false;
   auto variantviewValue = table_.cell_get_variant_view( uRow, uColumn );
   const bool bResult = ( variantviewValue < variantviewEnd || variantviewValue == variantviewEnd ) &&
                        ( variantviewBegin < variantviewValue || variantviewBegin == variantviewValue );
   return bResult;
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
bool is_exact( const TABLE& table_, uint64_t uRow, unsigned uColumn, const gd::variant_view& variantviewValue )
{
   auto variantviewCell = table_.cell_get_variant_view( uRow, uColumn );
   const bool bResult = variantviewCell == variantviewValue;
   return bResult;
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
uint64_t lower_bound_ascending( const TABLE& table_, unsigned uColumn, uint64_t uBegin, uint64_t uEnd, const gd::variant_view& variantviewValue )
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
 * @brief Finds the first row above a value in ascending order. If no row is above the value, returns -1.
 * @tparam TABLE table type.
 * @param table_ sorted table to inspect.
 * @param uColumn sorted column.
 * @param uBegin first row in the search interval.
 * @param uEnd one-past-the-last row in the search interval.
 * @param variantviewValue upper bound value.
 * @return The first row whose value is greater than the bound.
 */
template<typename TABLE>
int64_t upper_bound_ascending( const TABLE& table_, unsigned uColumn, uint64_t uBegin, uint64_t uEnd, const gd::variant_view& variantviewValue )
{
   const uint64_t uSearchEnd = uEnd;
   while( uBegin < uEnd )
   {
      uint64_t uMiddle = uBegin + ( uEnd - uBegin ) / 2;
      auto variantviewMiddle = table_.cell_get_variant_view( uMiddle, uColumn );
      if( variantviewValue < variantviewMiddle ) uEnd = uMiddle;
      else uBegin = uMiddle + 1;
   }

   return (uBegin < uSearchEnd) ? static_cast<int64_t>( uBegin ) : -1;
}

/** --------------------------------------------------------------------------- lower_bound_descending
 * @brief Finds the first row at or below a value in descending order. If no row is at or below the value, returns -1.
 * @tparam TABLE table type.
 * @param table_ sorted table to inspect.
 * @param uColumn sorted column.
 * @param uBegin first row in the search interval.
 * @param uEnd one-past-the-last row in the search interval.
 * @param variantviewValue first inclusive bound value.
 * @return The first row whose value is not greater than the bound.
 */
template<typename TABLE>
int64_t lower_bound_descending( const TABLE& table_, unsigned uColumn, uint64_t uBegin, uint64_t uEnd, const gd::variant_view& variantviewValue )
{
   while( uBegin < uEnd )
   {
      uint64_t uMiddle = uBegin + ( uEnd - uBegin ) / 2;
      auto variantviewMiddle = table_.cell_get_variant_view( uMiddle, uColumn );
      if( variantviewValue < variantviewMiddle ) uBegin = uMiddle + 1;
      else uEnd = uMiddle;
   }

   return (uBegin < uEnd) ? uBegin : -1;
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
int64_t upper_bound_descending( const TABLE& table_, unsigned uColumn, uint64_t uBegin, uint64_t uEnd, const gd::variant_view& variantviewValue )
{
   while( uBegin < uEnd )
   {
      uint64_t uMiddle = uBegin + ( uEnd - uBegin ) / 2;
      auto variantviewMiddle = table_.cell_get_variant_view( uMiddle, uColumn );
      if( variantviewMiddle < variantviewValue ) uEnd = uMiddle;
      else uBegin = uMiddle + 1;
   }

   return (uBegin < uEnd) ? uBegin : -1;
}

} // namespace detail

template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, uint64_t uFrom, uint64_t uCount, unsigned uColumn, const gd::variant_view& variantviewValue );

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
std::vector<uint64_t> find_between( const TABLE& table_, unsigned uColumn, const gd::variant_view& variantviewBegin, const gd::variant_view& variantviewEnd )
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
std::vector<uint64_t> find_between( const TABLE& table_, std::string_view stringColumn, const gd::variant_view& variantviewBegin, const gd::variant_view& variantviewEnd )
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
std::vector<uint64_t> find_between( const TABLE& table_, unsigned uColumn, const gd::variant_view& variantviewBegin, const gd::variant_view& variantviewEnd, bool bAscending )
{
   const auto& tableQuery = detail::get_table( table_ );                                  assert( uColumn < tableQuery.get_column_count() );
   std::vector<uint64_t> vectorRow;
   if( variantviewEnd < variantviewBegin ) return vectorRow;

   uint64_t uBegin = 0;
   uint64_t uEnd = 0;
   if( bAscending == true )
   {
      uBegin = detail::lower_bound_ascending( tableQuery, uColumn, 0, tableQuery.get_row_count(), variantviewBegin );
      int64_t iEnd = detail::upper_bound_ascending( tableQuery, uColumn, uBegin, tableQuery.get_row_count(), variantviewEnd );
      uEnd = (iEnd == -1) ? tableQuery.get_row_count() : static_cast<uint64_t>( iEnd );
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
std::vector<uint64_t> find_between( const TABLE& table_, std::string_view stringColumn, const gd::variant_view& variantviewBegin, const gd::variant_view& variantviewEnd, bool bAscending )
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
std::vector<uint64_t> find_between( const TABLE& table_, unsigned uColumn, const std::vector<uint64_t>& vectorRow, const gd::variant_view& variantviewBegin, const gd::variant_view& variantviewEnd )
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
std::vector<uint64_t> find_between( const TABLE& table_, std::string_view stringColumn, const std::vector<uint64_t>& vectorRow, const gd::variant_view& variantviewBegin, const gd::variant_view& variantviewEnd )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                                 assert( uColumn != (unsigned)-1 );
   return find_between( table_, uColumn, vectorRow, variantviewBegin, variantviewEnd );
}

/** --------------------------------------------------------------------------- find_equal
 * @brief Finds all rows whose column value equals a value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param variantviewValue value to match.
 * @return Matching row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_equal( table, 0, 42 );
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_equal( const TABLE& table_, unsigned uColumn, const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );                                           assert( uColumn < tableQuery.get_column_count() );
   return find_exact( tableQuery, 0, tableQuery.get_row_count(), uColumn, variantviewValue );
}

/** --------------------------------------------------------------------------- find_equal
 * @brief Finds all rows whose named column value equals a value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param stringColumn column name to inspect.
 * @param variantviewValue value to match.
 * @return Matching row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_equal( pTable, "name", "alpha" );
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_equal( const TABLE& table_, std::string_view stringColumn, const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                                 assert( uColumn != (unsigned)-1 );
   return find_equal( tableQuery, uColumn, variantviewValue );
}

/** --------------------------------------------------------------------------- find_equal
 * @brief Filters selected row indices by one exact column value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param vectorRow row indices to inspect.
 * @param variantviewValue value to match.
 * @return Matching row indices in the same order as `vectorRow`.
 */
template<typename TABLE>
std::vector<uint64_t> find_equal( const TABLE& table_, unsigned uColumn, const std::vector<uint64_t>& vectorRow, const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );                                           assert( uColumn < tableQuery.get_column_count() );
   std::vector<uint64_t> vectorResult;
   vectorResult.reserve( vectorRow.size() );

   for( uint64_t uRow : vectorRow )
   {
      assert( uRow < tableQuery.get_row_count() );
      if( detail::is_exact( tableQuery, uRow, uColumn, variantviewValue ) == true ) vectorResult.push_back( uRow );
   }

   return vectorResult;
}

/** --------------------------------------------------------------------------- find_equal
 * @brief Filters selected row indices by one named column value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param stringColumn column name to inspect.
 * @param vectorRow row indices to inspect.
 * @param variantviewValue value to match.
 * @return Matching row indices in the same order as `vectorRow`.
 */
template<typename TABLE>
std::vector<uint64_t> find_equal( const TABLE& table_, std::string_view stringColumn, const std::vector<uint64_t>& vectorRow, const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                                 assert( uColumn != (unsigned)-1 );
   return find_equal( tableQuery, uColumn, vectorRow, variantviewValue );
}

/** --------------------------------------------------------------------------- find_last_equal
 * @brief Finds the last contiguous row with the starting row's column value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uRow starting row; that row is included in the search.
 * @param uColumn column to inspect.
 * @param bForward `true` to search toward the last table row, `false` to search toward row zero.
 * @return The last matching row index, or `-1` when the starting row or column is invalid.
 * @code
 * uint64_t uLastRow = gd::table::query::find_last_equal( table, uRow, "value", true );
 * @endcode
 */
template<typename TABLE>
uint64_t find_last_equal( const TABLE& table_, uint64_t uRow, unsigned uColumn, bool bForward = true )
{
   const auto& tableQuery = detail::get_table( table_ );
                                                                                                    assert( uColumn < tableQuery.get_column_count() ); assert( uRow < tableQuery.get_row_count() );
   if( uColumn >= tableQuery.get_column_count() || uRow >= tableQuery.get_row_count() ) return -1;

   gd::variant_view variantviewValue = tableQuery.cell_get_variant_view( uRow, uColumn );
   uint64_t uLastRow = uRow;

   if( bForward == true )
   {
      uint64_t uRowCount = tableQuery.get_row_count();
      for( uint64_t uCandidateRow = uRow + 1; uCandidateRow < uRowCount; ++uCandidateRow )
      {
         gd::variant_view variantviewCandidate = tableQuery.cell_get_variant_view( uCandidateRow, uColumn );
         if( variantviewCandidate == variantviewValue ) uLastRow = uCandidateRow;
         else break;
      }
   }
   else
   {
      for( uint64_t uCandidateRow = uRow; uCandidateRow > 0; --uCandidateRow )
      {
         uint64_t uPreviousRow = uCandidateRow - 1;
         gd::variant_view variantviewCandidate = tableQuery.cell_get_variant_view( uPreviousRow, uColumn );
         if( variantviewCandidate == variantviewValue ) uLastRow = uPreviousRow;
         else break;
      }
   }

   return uLastRow;
}

/** --------------------------------------------------------------------------- find_last_equal
 * @brief Finds the last contiguous row with the starting row's named-column value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uRow starting row; that row is included in the search.
 * @param stringColumn column name to inspect.
 * @param bForward `true` to search toward the last table row, `false` to search toward row zero.
 * @return The last matching row index, or `-1` when the starting row or column is invalid.
 */
template<typename TABLE>
uint64_t find_last_equal( const TABLE& table_, uint64_t uRow, std::string_view stringColumn, bool bForward = true )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );
   return find_last_equal( tableQuery, uRow, uColumn, bForward );
}


/** --------------------------------------------------------------------------- find_in
 * @brief Finds rows whose column value matches any value in a list.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param vectorValue values accepted for the column.
 * @return Matching row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_in( table, 0, { 1, 2, 3 } );
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_in( const TABLE& table_, unsigned uColumn, const std::vector<gd::variant_view>& vectorValue )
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

/** --------------------------------------------------------------------------- find_in
 * @brief Finds rows whose named column value matches any value in a list.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param stringColumn column name to inspect.
 * @param vectorValue values accepted for the column.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_in( const TABLE& table_, std::string_view stringColumn, const std::vector<gd::variant_view>& vectorValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                                 assert( uColumn != (unsigned)-1 );
   return find_in( tableQuery, uColumn, vectorValue );
}

/** --------------------------------------------------------------------------- find_in
 * @brief Finds rows whose value is accepted for every listed column.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorColumnValue column indices and accepted values.
 * @return Matching row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_in( table,
 *     { { 0, { 1, 2 } }, { 1, { "alpha", "beta" } } } );
 * // column 0 is 1 or 2, and column 1 is "alpha" or "beta"
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_in(
   const TABLE& table_,
   const std::vector<std::pair<unsigned, std::vector<gd::variant_view>>>& vectorColumnValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<uint64_t> vectorRow;

   if( vectorColumnValue.empty() == true )
   {
      vectorRow.reserve( static_cast<std::size_t>( tableQuery.get_row_count() ) );
      for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ ) vectorRow.push_back( uRow );
      return vectorRow;
   }

   for( const auto& pairColumnValue : vectorColumnValue )
   {
      assert( pairColumnValue.first < tableQuery.get_column_count() );
   }

   for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ )
   {
      bool bMatch = true;
      for( const auto& pairColumnValue : vectorColumnValue )
      {
         bool bColumnMatch = false;
         for( const gd::variant_view& variantviewValue : pairColumnValue.second )
         {
            if( detail::is_exact( tableQuery, uRow, pairColumnValue.first, variantviewValue ) == true )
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

/** --------------------------------------------------------------------------- find_in
 * @brief Finds rows whose named column value matches every listed column condition.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorColumnValue named columns and accepted values.
 * @return Matching row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_in( pTable,
 *     { { "type", { 1, 2 } }, { "name", { "alpha", "beta" } } } );
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_in( const TABLE& table_, const std::vector<std::pair<std::string_view, std::vector<gd::variant_view>>>& vectorColumnValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<std::pair<unsigned, std::vector<gd::variant_view>>> vectorIndexValue;
   vectorIndexValue.reserve( vectorColumnValue.size() );

   for( const auto& pairColumnValue : vectorColumnValue )
   {
      unsigned uColumn = tableQuery.column_get_index( pairColumnValue.first );                      assert( uColumn != (unsigned)-1 );
      vectorIndexValue.emplace_back( uColumn, pairColumnValue.second );
   }

   return find_in( tableQuery, vectorIndexValue );
}

/** --------------------------------------------------------------------------- find_match
 * @brief Finds rows that equal every (column index, value) condition.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorMatch column indices and values; an empty list matches every row.
 * @return Matching row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_match( table,
 *     { { 0, 42 }, { 1, "alpha" } } );
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_match( const TABLE& table_, const std::vector<std::pair<unsigned, gd::variant_view>>& vectorMatch )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<uint64_t> vectorRow;

   if( vectorMatch.empty() == true )
   {
      vectorRow.reserve( static_cast<std::size_t>( tableQuery.get_row_count() ) );
      for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ ) vectorRow.push_back( uRow );
      return vectorRow;
   }

   for( const auto& pairMatch : vectorMatch ) assert( pairMatch.first < tableQuery.get_column_count() );

   for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ )
   {
      bool bMatch = true;
      for( const auto& pairMatch : vectorMatch )
      {
         if( detail::is_exact( tableQuery, uRow, pairMatch.first, pairMatch.second ) == false )
         {
            bMatch = false;
            break;
         }
      }

      if( bMatch == true ) vectorRow.push_back( uRow );
   }

   return vectorRow;
}

/** --------------------------------------------------------------------------- find_match
 * @brief Finds rows that equal every (column name, value) condition.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorMatch named columns and values; an empty list matches every row.
 * @return Matching row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_match( pTable,
 *     { { "type", 1 }, { "name", "alpha" } } );
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_match( const TABLE& table_, const std::vector<std::pair<std::string_view, gd::variant_view>>& vectorMatch )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<std::pair<unsigned, gd::variant_view>> vectorIndexValue;
   vectorIndexValue.reserve( vectorMatch.size() );

   for( const auto& pairMatch : vectorMatch )
   {
      unsigned uColumn = tableQuery.column_get_index( pairMatch.first );                      assert( uColumn != (unsigned)-1 );
      vectorIndexValue.emplace_back( uColumn, pairMatch.second );
   }

   return find_match( tableQuery, vectorIndexValue );
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Finds rows in a range whose column value equals an exact value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uFrom first row index to inspect.
 * @param uCount number of consecutive rows to inspect.
 * @param uColumn column to inspect.
 * @param variantviewValue exact value.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, uint64_t uFrom, uint64_t uCount, unsigned uColumn, const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   uint64_t uRowCount = tableQuery.get_row_count();
                                                                                                    assert( uColumn < tableQuery.get_column_count() );
   assert( uFrom <= uRowCount );
   if( uFrom > uRowCount ) return {};

   uint64_t uAvailableCount = uRowCount - uFrom;
   assert( uCount <= uAvailableCount );
   uCount = ( uCount < uAvailableCount ) ? uCount : uAvailableCount;

   std::vector<uint64_t> vectorRow;
   vectorRow.reserve( static_cast<std::size_t>( uCount ) );
   for( uint64_t uRow = uFrom; uRow < uFrom + uCount; uRow++ )
   {
      if( detail::is_exact( tableQuery, uRow, uColumn, variantviewValue ) == true ) vectorRow.push_back( uRow );
   }
   return vectorRow;
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Compatibility alias for the exact-value query family.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param variantviewValue exact value.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, unsigned uColumn, const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );                                           assert( uColumn < tableQuery.get_column_count() );
   return find_exact( tableQuery, 0, tableQuery.get_row_count(), uColumn, variantviewValue );
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Finds rows in a range whose named column value equals an exact value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uFrom first row index to inspect.
 * @param uCount number of consecutive rows to inspect.
 * @param stringColumn column name to inspect.
 * @param variantviewValue exact value.
 * @return Matching row indices in table order.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, uint64_t uFrom, uint64_t uCount, std::string_view stringColumn, const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                                 assert( uColumn != (unsigned)-1 );
   return find_exact( tableQuery, uFrom, uCount, uColumn, variantviewValue );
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
std::vector<uint64_t> find_exact( const TABLE& table_, std::string_view stringColumn, const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                                 assert( uColumn != (unsigned)-1 );
   return find_exact( tableQuery, 0, tableQuery.get_row_count(), uColumn, variantviewValue );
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
std::vector<uint64_t> find_exact( const TABLE& table_, unsigned uColumn, const std::vector<gd::variant_view>& vectorValue )
{
   const auto& tableQuery = detail::get_table( table_ );                                           assert( uColumn < tableQuery.get_column_count() );
   std::vector<bool> vectorMatched( static_cast<std::size_t>( tableQuery.get_row_count() ), false );

   for( const gd::variant_view& variantviewValue : vectorValue )
   {
      std::vector<uint64_t> vectorRow = find_exact( tableQuery, 0, tableQuery.get_row_count(), uColumn, variantviewValue );
      for( uint64_t uRow : vectorRow ) vectorMatched[static_cast<std::size_t>( uRow )] = true;
   }

   std::vector<uint64_t> vectorRow;
   for( uint64_t uRow = 0; uRow < tableQuery.get_row_count(); uRow++ )
   {
      if( vectorMatched[static_cast<std::size_t>( uRow )] == true ) vectorRow.push_back( uRow );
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
std::vector<uint64_t> find_exact( const TABLE& table_, std::string_view stringColumn, const std::vector<gd::variant_view>& vectorValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                                  assert( uColumn != (unsigned)-1 );
   return find_exact( table_, uColumn, vectorValue );
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Filters selected rows by one exact column value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param spanRow row indices to inspect.
 * @param variantviewValue exact value.
 * @return Matching row indices in the same order as `spanRow`.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, unsigned uColumn, const std::span<const uint64_t>& spanRow, const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );                                            assert( uColumn < tableQuery.get_column_count() );
   std::vector<uint64_t> vectorResult;
   vectorResult.reserve( spanRow.size() );

   for( uint64_t uRow : spanRow )
   {                                                                                                assert( uRow < tableQuery.get_row_count() );
      if( detail::is_exact( tableQuery, uRow, uColumn, variantviewValue ) == true ) vectorResult.push_back( uRow );
   }

   return vectorResult;
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Filters selected rows by one exact named-column value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param spanRow row indices to inspect.
 * @param stringColumn column name to inspect.
 * @param variantviewValue exact value.
 * @return Matching row indices in the same order as `spanRow`.
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, const std::span<const uint64_t>& spanRow, std::string_view stringColumn, const gd::variant_view& variantviewValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                                 assert( uColumn != (unsigned)-1 );
   return find_exact( tableQuery, uColumn, spanRow, variantviewValue );
}

/** --------------------------------------------------------------------------- find_if
 * @brief Filters selected rows by a callback that compares each exact column value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param uColumn column to inspect.
 * @param spanRow row indices to inspect.
 * @param callback_ callback receiving the cell value, row index, and break flag.
 * @return Matching row indices in the same order as `spanRow`.
 */
template<typename TABLE>
std::vector<uint64_t> find_if( const TABLE& table_, unsigned uColumn, const std::span<const uint64_t>& spanRow, std::function<bool( const gd::variant_view&, uint64_t, bool& )> callback_ )
{
   const auto& tableQuery = detail::get_table( table_ );                                            assert( uColumn < tableQuery.get_column_count() );
   std::vector<uint64_t> vectorResult;

   for( uint64_t uRow : spanRow )
   {
      assert( uRow < tableQuery.get_row_count() );
      bool bBreak = false;
      gd::variant_view variantviewValue = tableQuery.cell_get_variant_view( uRow, uColumn );
      if( callback_( variantviewValue, uRow, bBreak ) == true ) vectorResult.push_back( uRow );
      if( bBreak == true ) break;
   }

   return vectorResult;
}

/** --------------------------------------------------------------------------- find_if
 * @brief Filters selected rows by a callback that compares a named exact column value.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param spanRow row indices to inspect.
 * @param stringColumn column name to inspect.
 * @param callback_ callback receiving the cell value, row index, and break flag.
 * @return Matching row indices in the same order as `spanRow`.
 */
template<typename TABLE>
std::vector<uint64_t> find_if( const TABLE& table_, const std::span<const uint64_t>& spanRow, std::string_view stringColumn, std::function<bool( const gd::variant_view&, uint64_t, bool& )> callback_ )
{
   const auto& tableQuery = detail::get_table( table_ );
   unsigned uColumn = tableQuery.column_get_index( stringColumn );                                 assert( uColumn != (unsigned)-1 );
   return find_if( tableQuery, uColumn, spanRow, callback_ );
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
std::vector<uint64_t> find_exact( const TABLE& table_, const std::vector<unsigned>& vectorColumn, const std::vector<gd::variant_view>& vectorValue )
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
std::vector<uint64_t> find_exact( const TABLE& table_, const std::vector<std::string_view>& vectorColumn, const std::vector<gd::variant_view>& vectorValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<uint64_t> vectorRow;
   if( vectorColumn.size() != vectorValue.size() ) return vectorRow;

   std::vector<unsigned> vectorColumnIndex;
   vectorColumnIndex.reserve( vectorColumn.size() );
   for( std::string_view stringColumn : vectorColumn )
   {
      unsigned uColumn = tableQuery.column_get_index( stringColumn );                              assert( uColumn != (unsigned)-1 );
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
std::vector<uint64_t> find_exact( const TABLE& table_, const std::vector<std::pair<unsigned, std::vector<gd::variant_view>>>& vectorColumnValue )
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
 * @code
 * auto vectorRow = gd::table::query::find_exact( pTable, { { "type", 1 }, { "name", "a" } } );
 * // column "type" is 1, and column "name" is "a"
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, const std::vector<std::pair<std::string_view, std::vector<gd::variant_view>>>& vectorColumnValue )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<std::pair<unsigned, std::vector<gd::variant_view>>> vectorIndexValue;
   vectorIndexValue.reserve( vectorColumnValue.size() );

   for( const auto& pairColumnValue : vectorColumnValue )
   {
      unsigned uColumn = tableQuery.column_get_index( pairColumnValue.first );                      assert( uColumn != (unsigned)-1 );
      vectorIndexValue.emplace_back( uColumn, pairColumnValue.second );
   }
   return find_exact( table_, vectorIndexValue );
}

/** --------------------------------------------------------------------------- pointer overload
 * @brief Dereferences a table pointer before forwarding a range query.
 */
template<typename TABLE, typename... ARGUMENT>
requires std::is_pointer_v<std::remove_cvref_t<TABLE>>
std::vector<uint64_t> find_between( TABLE&& table_, ARGUMENT&&... argument )
{
   assert( table_ != nullptr );
   return find_between( *table_, std::forward<ARGUMENT>( argument )... );
}

/** --------------------------------------------------------------------------- pointer overload
 * @brief Dereferences a table pointer before forwarding an exact-value query.
 */
template<typename TABLE, typename... ARGUMENT>
requires std::is_pointer_v<std::remove_cvref_t<TABLE>>
std::vector<uint64_t> find_equal( TABLE&& table_, ARGUMENT&&... argument )
{
   assert( table_ != nullptr );
   return find_equal( *table_, std::forward<ARGUMENT>( argument )... );
}

/** --------------------------------------------------------------------------- pointer overload
 * @brief Dereferences a table pointer before forwarding a directional equal-value query.
 */
template<typename TABLE, typename... ARGUMENT>
requires std::is_pointer_v<std::remove_cvref_t<TABLE>>
int64_t find_last_equal( TABLE&& table_, ARGUMENT&&... argument )
{                                                                                                   assert( table_ != nullptr );
   return find_last_equal( *table_, std::forward<ARGUMENT>( argument )... );
}

/** --------------------------------------------------------------------------- pointer overload
 * @brief Dereferences a table pointer before forwarding an in-list query.
 */
template<typename TABLE, typename... ARGUMENT>
requires std::is_pointer_v<std::remove_cvref_t<TABLE>>
std::vector<uint64_t> find_in( TABLE&& table_, ARGUMENT&&... argument )
{                                                                                                   assert( table_ != nullptr );
   return find_in( *table_, std::forward<ARGUMENT>( argument )... );
}

/** --------------------------------------------------------------------------- pointer overload
 * @brief Dereferences a table pointer before forwarding a multi-column match query.
 */
template<typename TABLE, typename... ARGUMENT>
requires std::is_pointer_v<std::remove_cvref_t<TABLE>>
std::vector<uint64_t> find_match( TABLE&& table_, ARGUMENT&&... argument )
{                                                                                                   assert( table_ != nullptr );
   return find_match( *table_, std::forward<ARGUMENT>( argument )... );
}

/** --------------------------------------------------------------------------- pointer overload
 * @brief Dereferences a table pointer before forwarding a compatibility find_exact query.
 */
template<typename TABLE, typename... ARGUMENT>
requires std::is_pointer_v<std::remove_cvref_t<TABLE>>
std::vector<uint64_t> find_exact( TABLE&& table_, ARGUMENT&&... argument )
{                                                                                                   assert( table_ != nullptr );
   return find_exact( *table_, std::forward<ARGUMENT>( argument )... );
}

/** --------------------------------------------------------------------------- find_exact
 * @brief Finds rows matching named columns represented as variant views.
 * @tparam TABLE table or aggregate adapter type.
 * @param table_ table to inspect.
 * @param vectorMatch named columns and exact values.
 * @param tag_view distinguishes variant-view pair overloads.
 * @return Matching row indices in table order.
 * @code
 * auto vectorRow = gd::table::query::find_exact( pTable,
 *     { { gd::variant_view( "type" ), gd::variant_view( 1 ) },
 *       { gd::variant_view( "name" ), gd::variant_view( "alpha" ) } },
 *     gd::types::tag_view{} );
 * @endcode
 */
template<typename TABLE>
std::vector<uint64_t> find_exact( const TABLE& table_, const std::vector<std::pair<gd::variant_view, gd::variant_view>>& vectorMatch, gd::types::tag_view )
{
   const auto& tableQuery = detail::get_table( table_ );
   std::vector<std::pair<unsigned, gd::variant_view>> vectorMatchIndex;
   vectorMatchIndex.reserve( vectorMatch.size() );

   for( const auto& pairMatch : vectorMatch )
   {
      assert( pairMatch.first.is_string() == true );
      std::string_view stringColumn = pairMatch.first.as_string_view();
      unsigned uColumn = tableQuery.column_get_index( stringColumn );                      assert( uColumn != (unsigned)-1 );
      vectorMatchIndex.emplace_back( uColumn, pairMatch.second );
   }

   return find_match( tableQuery, vectorMatchIndex );
}

} // namespace query {

_GD_TABLE_END
