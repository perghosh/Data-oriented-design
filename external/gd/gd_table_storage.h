// @FILE [tag: table, storage, file] [description: Static table stored on disk with a configurable window of cached rows] [type: header] [name: gd_table_storage.h]

/**
 * \file gd_table_storage.h
 *
 * @brief Static disk backed table that is used the same way as the other GD tables.
 *
 * The in memory tables (`gd::table::arguments::table`, `gd::table::table`, `gd::table::table_column_buffer`) store
 * rows as fixed size blocks. A table stored on disk can't do that because rows can have different sizes and
 * each row can also carry extra named values. Each row is therefore stored as a record that can be skipped,
 * validated and walked in both directions.
 *
 * | Area                | Methods (Examples)                                                                 | Description                                                                          |
 * |---------------------|------------------------------------------------------------------------------------|--------------------------------------------------------------------------------------|
 * | Storage             | create(...), open(...), prepare(), commit(), clear()                               | Create a new file (write once), open an existing file, flush staged rows to disk.     |
 * | Window              | set_window_rows(...), get_window_rows(), get_cached_row_count()                    | Control how many rows are kept in memory when rows are read from disk.                |
 * | Column Management   | column_add(...), column_get_index(...), column_get_type(...), column_get_name(...) | Add columns (before prepare) and read column information.                             |
 * | Row Management      | row_add(...), row_set(...), row_get(...), row_get_previous(...), row_get_next(...) | Add rows while writing, move between rows while reading.                              |
 * | Cell Access         | cell_get_variant_view(...), cell_set(...), cell_set_null(...), cell_is_null(...)   | Read and write cell values, rows can also have extra named values.                    |
 * | Searching           | find(...)                                                                          | Find rows with matching value.                                                        |
 * | Iteration           | begin(), end(), row_begin(), row_end(), rows(), columns()                          | STL style iterators and the row/column helpers used by table templates.               |
 *
 * ## File layout
 *
 *     ╔════════════════════╗
 *     ║ file header        ║  magic, version, column count, row count, offset to first row
 *     ╠════════════════════╣
 *     ║ column 0 .. n      ║  column properties, followed by column name and alias
 *     ╠════════════════════╣
 *     ║ row 0              ║  row header (magic, identifier, size of previous record, payload size,
 *     ║                    ║  value count, extra value count) followed by payload with values
 *     ╠════════════════════╣
 *     ║ row 1 .. n         ║  each record is self contained, size of previous record makes it possible
 *     ╚════════════════════╝  to walk backwards
 *
 * Open validates the complete chain of row records once and keeps the offset for each row. That makes it
 * possible to go directly to any row. Only a configurable number of rows (the window) are kept in memory.
 *
 * @code
// Create table on disk, tables are written when commit is called
gd::table::storage::table tableStorage;
if( tableStorage.create( "items.gdt" ).first == true )
{
   tableStorage.column_add( "uint64", 0, "id" );
   tableStorage.column_add( "rstring", 128, "name" );
   tableStorage.prepare();
   tableStorage.row_add( { 7ULL, "seven" } );
   tableStorage.commit();           // table is now read only and reads rows from disk
}

// Open table and read rows, keep max 16 rows in memory
gd::table::storage::table tableRead;
tableRead.open( "items.gdt", 16 );
auto stringName = tableRead.cell_get_variant_view( 0, "name" ).as_string();
 * @endcode
 */

#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>                             
#include <fstream> 
#include <initializer_list>
#include <iosfwd>
#include <iterator>
#include <list>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "gd_table.h"
#include "gd_table_column.h"
#include "gd_types.h"
#include "gd_variant.h"
#include "gd_variant_view.h"

#ifndef _GD_TABLE_STORAGE_BEGIN
#  define _GD_TABLE_STORAGE_BEGIN namespace gd { namespace table { namespace storage {
#  define _GD_TABLE_STORAGE_END } } }
#endif

_GD_TABLE_STORAGE_BEGIN

/** ---------------------------------------------------------------------------
 * @class table
 * @brief Write once, read many table stored on disk
 *
 * Methods are named like the methods in the other table classes so templates that work with
 * tables can work with this table. A table is first created and filled, `commit` writes the
 * file and reopens it as a read only table. Values returned from cell methods are views into
 * the row window, convert them to owning values before enough other rows are read to remove the row from the window.
 *
 * @code
gd::table::storage::table tableStorage;
tableStorage.open( "items.gdt" );
for( auto it : tableStorage ) { auto stringName = it.cell_get_variant_view( "name" ).as_string(); }
 * @endcode
 */
class table
{
public:
   enum
   {
      eFileVersion         = 1,           ///< file format version
      eDefaultWindowRows   = 64,          ///< default number of rows kept in memory when table is read from disk
      eMaximumNameSize     = 0x0010'0000, ///< max size in bytes for column name and alias
      eMaximumRecordSize   = 0x1000'0000, ///< max size in bytes for payload in one row

      eFlagOpen            = 0x0000'0100, ///< table is open and rows can be read from disk
      eFlagPrepared        = 0x0000'0200, ///< table is prepared
      eFlagWritable        = 0x0000'0400, ///< table is created and rows can be added, commit writes the file
      eFlagError           = 0x0000'0800, ///< table has an error
      eFlagKeepOpen        = 0x0000'1000, ///< file is kept open after commit, default is to close the file and reopen it as read only
   };

   // ## iterators ------------------------------------------------------------

   /**
    * @brief iterator to move trough rows in table
    */
   struct iterator_row                                                        // ## @API [tag: iterator] [description: row iterator for table]
   {
      iterator_row(): m_uRow(0), m_ptable(nullptr) {}
      iterator_row( uint64_t uRow, table* ptable ): m_uRow(uRow), m_ptable(ptable ) {}

      auto operator*() const { return gd::table::row<table>( m_ptable, m_uRow ); }

      bool operator==( const iterator_row& o ) const { assert( o.m_ptable == m_ptable ); return o.m_uRow == m_uRow; }
      bool operator!=( const iterator_row& o ) const { assert( o.m_ptable == m_ptable ); return o.m_uRow != m_uRow; }

      uint64_t get_row() const noexcept { return m_uRow; }
      int64_t get_irow() const noexcept { return (int64_t)m_uRow; }

      iterator_row& operator++() { m_uRow++; return *this; }
      iterator_row operator++(int) { iterator_row it_ = *this; ++(*this); return it_; }
      iterator_row& operator--() { m_uRow--; return *this; }
      iterator_row operator--(int) { iterator_row it_ = *this; --(*this); return it_; }

      iterator_row operator+( std::ptrdiff_t iDistance ) const { return iterator_row( (uint64_t)( (std::ptrdiff_t)m_uRow + iDistance ), m_ptable ); }
      iterator_row operator-( std::ptrdiff_t iDistance ) const { return iterator_row( (uint64_t)( (std::ptrdiff_t)m_uRow - iDistance ), m_ptable ); }
      std::ptrdiff_t operator-( const iterator_row& o ) const { return (std::ptrdiff_t)m_uRow - (std::ptrdiff_t)o.m_uRow; }

      gd::variant_view cell_get_variant_view( unsigned uIndex ) const { return m_ptable->cell_get_variant_view( m_uRow, uIndex ); }
      gd::variant_view cell_get_variant_view( const std::string_view& stringName ) const { return m_ptable->cell_get_variant_view( m_uRow, stringName ); }
      std::vector< gd::variant_view > cell_get_variant_view() const { return m_ptable->cell_get_variant_view( m_uRow ); }
      bool cell_is_null( unsigned uColumn ) const { return m_ptable->cell_is_null( m_uRow, uColumn ); }

      void cell_set( unsigned uColumn, const gd::variant_view& variantviewValue ) { m_ptable->cell_set( m_uRow, uColumn, variantviewValue ); }
      void cell_set( const std::string_view& stringName, const gd::variant_view& variantviewValue ) { m_ptable->cell_set( m_uRow, stringName, variantviewValue ); }

      uint64_t m_uRow;     ///< active row index
      table* m_ptable;     ///< pointer to table that owns the iterator
   };

   struct const_iterator_row
   {
      const_iterator_row(): m_uRow(0), m_ptable(nullptr) {}
      const_iterator_row( uint64_t uRow, const table* ptable ): m_uRow(uRow), m_ptable(ptable) {}

      auto operator*() const { return gd::table::row<const table>( m_ptable, m_uRow ); }

      bool operator==( const const_iterator_row& o ) const { assert( o.m_ptable == m_ptable ); return o.m_uRow == m_uRow; }
      bool operator!=( const const_iterator_row& o ) const { assert( o.m_ptable == m_ptable ); return o.m_uRow != m_uRow; }

      uint64_t get_row() const noexcept { return m_uRow; }
      int64_t get_irow() const noexcept { return (int64_t)m_uRow; }

      const_iterator_row& operator++() { m_uRow++; return *this; }
      const_iterator_row operator++(int) { const_iterator_row it_ = *this; ++(*this); return it_; }
      const_iterator_row& operator--() { m_uRow--; return *this; }
      const_iterator_row operator--(int) { const_iterator_row it_ = *this; --(*this); return it_; }

      const_iterator_row operator+( std::ptrdiff_t iDistance ) const { return const_iterator_row( (uint64_t)( (std::ptrdiff_t)m_uRow + iDistance ), m_ptable ); }
      const_iterator_row operator-( std::ptrdiff_t iDistance ) const { return const_iterator_row( (uint64_t)( (std::ptrdiff_t)m_uRow - iDistance ), m_ptable ); }
      std::ptrdiff_t operator-( const const_iterator_row& o ) const { return (std::ptrdiff_t)m_uRow - (std::ptrdiff_t)o.m_uRow; }

      gd::variant_view cell_get_variant_view( unsigned uIndex ) const { return m_ptable->cell_get_variant_view( m_uRow, uIndex ); }
      gd::variant_view cell_get_variant_view( const std::string_view& stringName ) const { return m_ptable->cell_get_variant_view( m_uRow, stringName ); }
      std::vector< gd::variant_view > cell_get_variant_view() const { return m_ptable->cell_get_variant_view( m_uRow ); }
      bool cell_is_null( unsigned uColumn ) const { return m_ptable->cell_is_null( m_uRow, uColumn ); }

      uint64_t m_uRow;
      const table* m_ptable;
   };

public:
   // ## stl container aliases, simplify for templates using table data

   using column_value_type = detail::column;
   using column_const_value_type = const detail::column;
   using column_iterator = detail::columns::iterator;
   using column_const_iterator = detail::columns::const_iterator;
   typedef std::random_access_iterator_tag iterator_category;

   using row_value_type = std::vector<gd::table::cell<table> >;  ///< used to simplify stl and containers working with table rows
   using row_const_value_type = const std::vector<gd::table::cell<table> >;///< used to simplify stl and containers working with table rows
   using row_iterator = iterator_row;
   using row_const_iterator = const_iterator_row;
   using row_difference_type = std::ptrdiff_t;

   using value_type = row_value_type;
   using const_value_type = row_const_value_type;
   using iterator = iterator_row;
   using const_iterator = const_iterator_row;
   using difference_type = row_difference_type;

private:
   // ## stored data, used when rows are staged for writing and when rows are read from disk

   /// Value for one cell stored as raw bytes together with type information
   struct stored_value
   {
      uint32_t m_uType = gd::variant_type::eTypeUnknown;  ///< value type, same as type in variant_view
      uint32_t m_uLength = 0;                             ///< length in the unit used for the type (characters for text)
      std::vector<uint8_t> m_vectorData;                  ///< value bytes
   };

   /// Row local value that isn't connected to any column in the table
   struct stored_extra_value
   {
      std::string m_stringName;
      stored_value m_value;
   };

   /// All values for one row
   struct row_data
   {
      uint64_t m_uIdentifier = 0;
      std::vector<stored_value> m_vectorValue;            ///< one value for each column
      std::vector<stored_extra_value> m_vectorExtraValue; ///< named values that only exists for this row
   };

   /// Row kept in window
   struct row_cache
   {
      uint64_t m_uRow = 0;
      row_data m_row;
   };

   // ## @API [tag: construct] [description: table construction, tables stored on disk can't be copied]
public:
   table() {}
   table( const table& ) = delete;
   table( table&& ) = delete;
   table& operator=( const table& ) = delete;
   table& operator=( table&& ) = delete;
   ~table() {}

   // ## @API [tag: operator] [description: table operators]
public:
   std::vector<gd::variant_view> operator[]( uint64_t uRow ) const { return row_get_variant_view( uRow ); }

   gd::variant_view operator()( uint64_t uRow, unsigned uColumn ) const { return cell_get_variant_view( uRow, uColumn ); }
   gd::variant_view operator()( uint64_t uRow, const std::string_view& stringName ) const { return cell_get_variant_view( uRow, stringName ); }

   cell<table> operator[](const std::pair<uint64_t, unsigned>& pairCell) noexcept { return cell<table>(this, pairCell.first, pairCell.second); }
   cell<table> operator[](const std::pair<uint64_t, unsigned>& pairCell) const noexcept { return cell<table>(const_cast<table*>(this), pairCell.first, pairCell.second); }

// ## methods ------------------------------------------------------------------
public:
/** \name GET/SET
*///@{
   uint32_t get_flags() const noexcept { return 0; }
   unsigned get_column_count() const noexcept { return (unsigned)m_columns.size(); }
   /// Number of rows, rows staged for writing or rows found in file
   uint64_t get_row_count() const noexcept { return is_writeable() ? (uint64_t)m_vectorRow.size() : (uint64_t)m_vectorRowOffset.size(); }
   /// Rows are not reserved in a table stored on disk, same as number of rows
   uint64_t get_reserved_row_count() const noexcept { return get_row_count(); }
   /// Last valid row index
   uint64_t get_row_back() const noexcept { assert( get_row_count() != 0 ); return get_row_count() - 1; }
   /// return pointer to internal columns object
   detail::columns* get_columns() noexcept { return &m_columns; }
   const detail::columns* get_columns() const noexcept { return &m_columns; }
   /// Max number of rows kept in memory when table is read
   std::size_t get_window_rows() const noexcept { return m_uWindowRows; }
   /// Number of rows that are in memory right now
   std::size_t get_cached_row_count() const noexcept { return m_listRowCache.size(); }
   void set_window_rows( std::size_t uWindowRows );
   const std::string& get_path() const noexcept { return m_stringPath; }
   /// Last error, empty if no error has been found
   const std::string& get_error() const noexcept { return m_stringError; }

// @API [tag: state] [description: state methods, check state flags] [jump: state__]
   /// table is created and rows can be added, call commit to write them
   bool is_writeable() const noexcept { return (m_uFlags & eFlagWritable) != 0; }
   void set_writeable(bool bWriteable) noexcept { if(bWriteable) m_uFlags |= eFlagWritable; else m_uFlags &= ~eFlagWritable; }
   /// table is committed or opened and rows are read from disk
   bool is_open() const noexcept { return (m_uFlags & eFlagOpen) != 0; }
   void set_open(bool bOpen) noexcept { if(bOpen) m_uFlags |= eFlagOpen; else m_uFlags &= ~eFlagOpen; }
   /// table is prepared and columns can't be added or removed
   bool is_prepared() const noexcept { return (m_uFlags & eFlagPrepared) != 0; }
   void set_prepared(bool bPrepared) noexcept { if(bPrepared) m_uFlags |= eFlagPrepared; else m_uFlags &= ~eFlagPrepared; }
   /// table has an error, check get_error for details
   bool is_error() const noexcept { return (m_uFlags & eFlagError) != 0; }
   void set_error() noexcept { m_uFlags |= eFlagError; }
   /// file is kept open after commit, default is to close the file and reopen it as read only
   bool is_keep_open() const noexcept { return (m_uFlags & eFlagKeepOpen) != 0; }
   void set_keep_open(bool bKeepOpen) noexcept;   // cpp: also closes the file when set to false
   /// Null values are always supported, a null cell is stored without data. Templates use this to know if cell_is_null needs to be checked.
   bool is_null() const noexcept { return true; }
   std::size_t size() const noexcept { return (std::size_t)get_row_count(); }
   bool empty() const noexcept { return get_row_count() == 0; }
//@}

/** \name OPERATION
*///@{

   // ## @API [tag: storage] [description: create, open and write table file]

   /// @name storage
   /// Create a new table file or open an existing, all methods return a pair with state and error text
   /// Parameters:
   /// - `stringPath` path to table file
   /// - `uWindowRows` max number of rows kept in memory when table is read, minimum is one row
   /// - `tableSource` any table with same interface, columns and rows are copied to the file
   ///@{
   std::pair<bool, std::string> create( std::string_view stringPath, std::size_t uWindowRows = eDefaultWindowRows );
   template<typename TABLE>
   std::pair<bool, std::string> create( std::string_view stringPath, const TABLE& tableSource, std::size_t uWindowRows = eDefaultWindowRows )
      requires requires( const TABLE& tableValue ) { tableValue.get_column_count(); tableValue.column_get_size( 0u ); tableValue.get_row_count(); tableValue.cell_get_variant_view( uint64_t{ 0 } ); };
   std::pair<bool, std::string> open( std::string_view stringPath, std::size_t uWindowRows = eDefaultWindowRows );
   ///@}

   std::pair<bool, std::string> prepare();
   std::pair<bool, std::string> commit();
   void clear();

   // ## @API [tag: column] [description: column management methods]

   /// @name column_add
   /// Add columns to table, this is done before table is prepared. Remember to call @see prepare before adding data
   /// Parameters:
   /// - `uColumnType` type of column to add @see: gd::types::enumType
   /// - `stringType` type of columns as string name, will be converted to the type number
   /// - `uSize` if type do not have a fixed size then size will have the maximum length for text
   /// - `columnToAdd` has all column properties for column to add
   /// - `stringName` name for column
   /// - `stringAlias` alias name for column (column can have both name and alias)
   ///@{
   table& column_add( const detail::column& columnToAdd ) { assert( is_writeable() == true ); assert( is_prepared() == false ); m_columns.add( columnToAdd ); return *this; }
   table& column_add( unsigned uColumnType, const std::string_view& stringName ) { return column_add( uColumnType, 0, stringName ); }
   table& column_add( unsigned uColumnType, unsigned uSize ) { assert( is_writeable() == true ); assert( is_prepared() == false ); m_columns.add( uColumnType, uSize ); return *this; }
   table& column_add( unsigned uColumnType, unsigned uSize, const std::string_view& stringName ) { return column_add( uColumnType, uSize, stringName, std::string_view{} ); }
   table& column_add( unsigned uColumnType, unsigned uSize, const std::string_view& stringName, const std::string_view& stringAlias ) { assert( is_writeable() == true ); assert( is_prepared() == false ); m_columns.add( uColumnType, uSize, stringName, stringAlias ); return *this; }
   table& column_add( const std::string_view& stringType, unsigned uSize, const std::string_view& stringName ) { return column_add( (unsigned)gd::types::type_g( stringType ), uSize, stringName ); }
   table& column_add( const std::string_view& stringType, unsigned uSize, const std::string_view& stringName, const std::string_view& stringAlias ) { return column_add( (unsigned)gd::types::type_g( stringType ), uSize, stringName, stringAlias ); }
   table& column_add( const std::vector<std::tuple<std::string_view, unsigned, std::string_view>>& vectorColumn, tag_type_name );
   ///@}

   /// remove all columns, this is only valid before table is prepared
   void column_prepare() { m_columns.clear(); }

   unsigned column_get_index( const std::string_view& stringName ) const noexcept;
   unsigned column_get_index( const std::string_view& stringAlias, tag_alias ) const noexcept;
   unsigned column_get_type( unsigned uColumn ) const { return m_columns.type( uColumn ); }
   unsigned column_get_ctype( unsigned uColumn ) const { return m_columns.ctype( uColumn ); }
   unsigned column_get_size( unsigned uColumn ) const { return m_columns.size( uColumn ); }
   std::string_view column_get_name( unsigned uColumn ) const { return m_columns.name( uColumn ); }
   std::string_view column_get_alias( unsigned uColumn ) const { return m_columns.alias( uColumn ); }
   detail::column column_get( std::size_t uColumn ) { return *m_columns.get( (unsigned)uColumn ); }
   const detail::column& column_get( std::size_t uColumn ) const { return *m_columns.get( (unsigned)uColumn ); }
   std::size_t column_size() const noexcept { return m_columns.size(); }
   bool column_empty() const noexcept { return m_columns.empty(); }
   column_iterator column_begin() { return m_columns.begin(); }
   column_iterator column_end() { return m_columns.end(); }
   column_const_iterator column_begin() const { return m_columns.begin(); }
   column_const_iterator column_end() const { return m_columns.end(); }
   gd::table::columns<table> columns() { return gd::table::columns<table>( this ); }

   // ## @API [tag: row] [description: row methods, add rows while writing and move between rows while reading]

   /// Add one empty row, row index to the new row is returned
   uint64_t row_add_one();
   /// Add empty rows
   void row_add( uint64_t uCount ) { for( uint64_t u = 0; u < uCount; u++ ) { row_add_one(); } }
   /// Add one row with values, values are matched with columns in the order they are added
   void row_add( const std::vector<gd::variant_view>& vectorValue ) { row_set( row_add_one(), vectorValue ); }
   void row_add( const std::initializer_list<gd::variant_view>& listValue ) { row_add( std::vector<gd::variant_view>( listValue ) ); }
   void row_add( const std::vector<gd::variant_view>& vectorValue, tag_convert ) { row_set( row_add_one(), vectorValue, tag_convert{} ); }

   void row_set( uint64_t uRow, const std::vector<gd::variant_view>& vectorValue );
   void row_set( uint64_t uRow, const std::initializer_list<gd::variant_view>& listValue ) { row_set( uRow, std::vector<gd::variant_view>( listValue ) ); }
   void row_set( uint64_t uRow, const std::vector<gd::variant_view>& vectorValue, tag_convert );
   void row_set( uint64_t uRow, const std::initializer_list<gd::variant_view>& listValue, tag_convert ) { row_set( uRow, std::vector<gd::variant_view>( listValue ), tag_convert{} ); }
   /// Set named values in row, names that are not columns are stored as extra values for the row
   void row_set( uint64_t uRow, const std::vector<std::pair<std::string_view, gd::variant_view>>& vectorValue );

   /// Set identifier for row, identifier is stored in the row record and has no meaning for the table
   void row_set_identifier( uint64_t uRow, uint64_t uIdentifier ) { assert( is_writeable() == true ); assert( uRow < m_vectorRow.size() ); m_vectorRow[(std::size_t)uRow].m_uIdentifier = uIdentifier; }
   uint64_t row_get_identifier( uint64_t uRow ) const { assert( uRow < get_row_count() ); return is_writeable() ? m_vectorRow[(std::size_t)uRow].m_uIdentifier : m_vectorRowIdentifier[(std::size_t)uRow]; }

   /// Index to previous row, -1 if row is the first row
   int64_t row_get_previous( uint64_t uRow ) const noexcept { return uRow > 0 ? (int64_t)( uRow - 1 ) : -1; }
   /// Index to next row, -1 if row is the last row
   int64_t row_get_next( uint64_t uRow ) const noexcept { return ( uRow + 1 ) < get_row_count() ? (int64_t)( uRow + 1 ) : -1; }

   std::size_t row_size() const noexcept { return (std::size_t)get_row_count(); }
   bool row_empty() const noexcept { return get_row_count() == 0; }

   row_value_type row_get( uint64_t uRow, tag_cell );
   row_const_value_type row_get( uint64_t uRow, tag_cell ) const;
   std::vector<gd::variant_view> row_get_variant_view( uint64_t uRow ) const { return cell_get_variant_view( uRow ); }

   // ## @API [tag: iterator] [description: iterators and helpers for templates working with tables]
   iterator_row row_begin() { return iterator_row( 0, this ); }
   iterator_row row_end() { return iterator_row( get_row_count(), this ); }
   const_iterator_row row_begin() const { return const_iterator_row( 0, this ); }
   const_iterator_row row_end() const { return const_iterator_row( get_row_count(), this ); }
   const_iterator_row row_cbegin() const { return const_iterator_row( 0, this ); }
   const_iterator_row row_cend() const { return const_iterator_row( get_row_count(), this ); }

   iterator begin() { return row_begin(); }
   iterator end() { return row_end(); }
   const_iterator begin() const { return row_begin(); }
   const_iterator end() const { return row_end(); }
   const_iterator cbegin() const { return row_cbegin(); }
   const_iterator cend() const { return row_cend(); }

   gd::table::rows<table> rows() { return gd::table::rows<table>( this ); }

   // ## @API [tag: cell] [description: cell methods, read values from window or set values while writing]

   /// @name cell_get_variant_view
   /// Get cell value as a view. Value is a view into the row window so it is only valid until the row is removed from the window.
   /// Name can be a column name or the name for an extra value stored in the row. Methods without row use the last row.
   ///@{
   gd::variant_view cell_get_variant_view( uint64_t uRow, unsigned uColumn ) const;
   gd::variant_view cell_get_variant_view( uint64_t uRow, const std::string_view& stringName ) const;
   gd::variant_view cell_get_variant_view( uint64_t uRow, unsigned uColumn, tag_raw ) const { return cell_get_variant_view( uRow, uColumn ); }
   gd::variant_view cell_get_variant_view( uint64_t uRow, const std::string_view& stringName, tag_not_null ) const { return cell_get_variant_view( uRow, stringName ); }
   gd::variant_view cell_get_variant_view( const std::string_view& stringName ) const { assert( get_row_count() != 0 ); return cell_get_variant_view( get_row_count() - 1, stringName ); }
   std::vector<gd::variant_view> cell_get_variant_view( uint64_t uRow ) const;
   ///@}

   template<typename TYPE>
   TYPE cell_get( uint64_t uRow, unsigned uColumn ) const { return cell_get_variant_view( uRow, uColumn ).template as<TYPE>(); }

   bool cell_is_null( uint64_t uRow, unsigned uColumn ) const { return cell_get_variant_view( uRow, uColumn ).is_null(); }
   bool cell_is_null( uint64_t uRow, const std::string_view& stringName ) const { return cell_get_variant_view( uRow, stringName ).is_null(); }
   unsigned cell_get_length( uint64_t uRow, unsigned uColumn ) const noexcept;

   /// @name cell_set
   /// Set cell value in a row that is staged for writing. If name isn't a column then the value is added as an extra value in the row.
   /// `tag_convert` converts value to the column type.
   ///@{
   void cell_set( uint64_t uRow, unsigned uColumn, const gd::variant_view& variantviewValue );
   void cell_set( uint64_t uRow, const std::string_view& stringName, const gd::variant_view& variantviewValue );
   void cell_set( uint64_t uRow, unsigned uColumn, const gd::variant_view& variantviewValue, tag_convert );
   void cell_set( uint64_t uRow, const std::string_view& stringName, const gd::variant_view& variantviewValue, tag_convert );
   ///@}
   void cell_set_null( uint64_t uRow, unsigned uColumn ) { cell_set( uRow, uColumn, gd::variant_view{} ); }
   void cell_set_null( uint64_t uRow, const std::string_view& stringName ) { cell_set( uRow, stringName, gd::variant_view{} ); }

   // ## @API [tag: find] [description: find rows with matching value]
   int64_t find( unsigned uColumn, uint64_t uStartRow, uint64_t uCount, const gd::variant_view& variantviewFind ) const;
   int64_t find( unsigned uColumn, const gd::variant_view& variantviewFind ) const { return find( uColumn, 0, get_row_count(), variantviewFind ); }
   int64_t find( const std::string_view& stringName, const gd::variant_view& variantviewFind ) const;
//@}

protected:
/** \name INTERNAL
*///@{
   const row_data* get_row_data( uint64_t uRow ) const;
   bool read_row_data( uint64_t uRow, row_data& rowValue ) const;
   void set_write_error( const std::string_view& stringError );
   std::pair<bool, std::string> set_error( const std::string_view& stringError );
//@}

   // ## static helpers used to write and read the file format -----------------------
private:
   static constexpr uint64_t file_magic_s() { return 0x3157'5447'4447'4c47ULL; }
   static constexpr uint32_t row_magic_s() { return 0x3157'4f52U; }
   static constexpr uint64_t file_header_size_s() { return sizeof( uint64_t ) + sizeof( uint32_t ) * 2 + sizeof( uint64_t ) * 2; }
   static constexpr uint64_t column_header_size_s() { return sizeof( uint32_t ) * 8; }
   static constexpr uint64_t row_header_size_s() { return sizeof( uint32_t ) + sizeof( uint64_t ) * 3 + sizeof( uint32_t ) * 2; }
   static constexpr uint64_t value_header_size_s() { return sizeof( uint32_t ) * 3 + sizeof( uint64_t ); }

   template<typename TYPE>
   static void write_value_s( std::ostream& ostreamFile, const TYPE& value );
   template<typename TYPE>
   static bool read_value_s( std::istream& istreamFile, TYPE& value );
   template<typename TYPE>
   static bool read_buffer_value_s( const std::vector<uint8_t>& vectorBuffer, std::size_t& uPosition, TYPE& value );
   static bool read_string_s( std::istream& istreamFile, uint64_t uSize, std::string& stringValue );
   static bool store_value_s( const gd::variant_view& variantviewValue, stored_value& valueStored );
   static gd::variant_view to_variant_view_s( const stored_value& valueStored );
   static uint64_t calculate_value_size_s( const stored_value& valueStored, const std::string_view& stringName ) { return value_header_size_s() + stringName.size() + valueStored.m_vectorData.size(); }
   static uint64_t calculate_payload_size_s( const row_data& rowValue );
   static void write_stored_value_s( std::ostream& ostreamFile, const std::string_view& stringName, const stored_value& valueStored );
   static bool read_stored_value_s( const std::vector<uint8_t>& vectorBuffer, std::size_t& uPosition, std::string& stringName, stored_value& valueStored );

   // ## attributes ----------------------------------------------------------------
protected:
   mutable unsigned m_uFlags = 0;                     ///< table flags, not used in this table
   detail::columns m_columns;                         ///< column information, same logic as in the other tables

   std::string m_stringPath;                          ///< path to table file
   mutable std::ifstream m_ifstreamFile;              ///< file stream for reading rows from disk

   mutable std::string m_stringError;                 ///< last error

   std::size_t m_uWindowRows = eDefaultWindowRows;    ///< max number of rows kept in memory when table is read
   std::vector<row_data> m_vectorRow;                 ///< rows staged for writing, empty when table is read from disk
   std::vector<uint64_t> m_vectorRowOffset;           ///< file offset for each row
   std::vector<uint64_t> m_vectorRowIdentifier;       ///< identifier for each row
   mutable std::list<row_cache> m_listRowCache;       ///< row window, last used row is first
};

/// @brief Set if file is kept open after commit, default is to close the file and reopen it as read only
inline void table::set_keep_open(bool bKeepOpen) noexcept
{
   if(bKeepOpen == true) { m_uFlags |= eFlagKeepOpen; return; }
   m_uFlags &= ~eFlagKeepOpen;
   m_ifstreamFile.close();
}

/** ---------------------------------------------------------------------------
 * @brief Create table file from another table
 * @code
gd::table::arguments::table tableSource( 0u, { { "uint64", 0, "id" }, { "rstring", 0, "name" } }, gd::table::tag_prepare{} );
tableSource.row_add( { 1ULL, "one" } );
gd::table::storage::table tableStorage;
tableStorage.create( "items.gdt", tableSource );
 * @endcode
 * @tparam TABLE type for table where columns and rows are copied from
 * @param stringPath path to file that is created
 * @param tableSource table to copy
 * @param uWindowRows max number of rows kept in memory when table is read
 * @return std::pair<bool, std::string> true and empty string if ok, false and error text if failed
*/
template<typename TABLE>
std::pair<bool, std::string> table::create( std::string_view stringPath, const TABLE& tableSource, std::size_t uWindowRows )
   requires requires( const TABLE& tableValue ) { tableValue.get_column_count(); tableValue.column_get_size( 0u ); tableValue.get_row_count(); tableValue.cell_get_variant_view( uint64_t{ 0 } ); }
{
   auto pairResult = create( stringPath, uWindowRows );
   if( pairResult.first == false ) return pairResult;

   for( unsigned uColumn = 0; uColumn < tableSource.get_column_count(); uColumn++ )
   {
      detail::column columnAdd;                          // other tables have their own column type, copy values to column used by storage table
      columnAdd.type( tableSource.column_get_type( uColumn ) );
      columnAdd.ctype( tableSource.column_get_ctype( uColumn ) );
      columnAdd.size( tableSource.column_get_size( uColumn ) );
      columnAdd.primitive_size( gd::types::value_size_g( tableSource.column_get_ctype( uColumn ) ) );
      columnAdd.name( tableSource.column_get_name( uColumn ) );
      columnAdd.alias( tableSource.column_get_alias( uColumn ) );
      column_add( columnAdd );
   }

   pairResult = prepare();
   if( pairResult.first == false ) return pairResult;

   for( uint64_t uRow = 0; uRow < tableSource.get_row_count(); uRow++ ) { row_add( tableSource.cell_get_variant_view( uRow ) ); }
   return commit();
}

_GD_TABLE_STORAGE_END
