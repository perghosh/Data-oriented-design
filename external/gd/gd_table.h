// @FILE [tag: table, core] [description: Core functionality for tables] [type: header] [name: gd_table.h]

/**
 * @file gd_table.h
 *
 * @brief Common table logic. Include this in all table related functionality.
 * 
 * Sections — double-click a marker, then Ctrl+F3 / F3 to jump.
 *
 * cell__                        cell<TABLE> struct, represents a single cell in a table, provides type conversion, assignment, and access to cell value
 * cell_reference__              cell_reference struct, Excel-style cell address helper (A1/R1C1) for table cell indexing
 *
| Object         | Key Methods / Members (Examples)                                   | Description                                                                                |
|----------------|--------------------------------------------------------------------|-----------------------------------------------------------------------------------------------|
| cell<TABLE>    | operator=, operator T(), as_variant(...), m_ptable, m_uRow, m_uColumn | Represents a single cell in a table, provides type conversion, assignment, and access to cell value. |
| columns<TABLE> | operator[], size(), empty(), begin(), end(), m_ptable              | Container for columns in a table, supports iteration and access by index.                     |
| row<TABLE>     | operator[], get_row(), cell_get_variant_view(...), cell_set(...), size(), m_uRow, m_ptable | Represents a single row, allows access to cells by index or name, and setting cell values.     |
| rows<TABLE>    | operator[], size(), empty(), begin(), end(), m_ptable           | Container for rows, supports iteration and access by index.                                   |
| cell_reference | try_parse_a1_s(...), try_parse_r1c1_s(...), parse_s(...), m_uRow, m_uColumn | Excel-style cell address helper (A1/R1C1) for table cell indexing. |
| range          | contains(...), intersects(...), normalize(), empty(), count(), rows(), cells(), m_uRow1, m_uRow2, m_uColumn1, m_uColumn2 | Represents a rectangular area in a table, provides range operations and iterators.            |
| page           | first(), last(), next(), goto_first_page(), goto_last_page(), get_page_count(), set_flags(...), m_uPage, m_uPageSize, m_uHeader, m_uFooter, m_uRowCount | Manages paging of rows, tracks page boundaries, flags, and navigation.                        |
| names          | add(...), get(...), reserve(...), resize(...), clear(), size(), empty(), m_pbBufferNames | Manages a buffer of constant strings (e.g., column names), supports adding and retrieving names. |
| reference      | read(...), write(...), serialize(...), add_reference(), release(), data(), size(), capacity(), m_iReferenceCount, m_uType, m_uSize, m_uCapacity | Stores binary or string data with reference counting, supports serialization and memory management. |
| references     | add(...), set(...), find(...), clear(), size(), empty(), begin(), end(), m_vectorReference | Container for multiple reference objects, supports adding, finding, and iterating references.  |
| argument::column | type(), size(), name(), alias(), clear(), m_uType, m_uSize, m_stringName, m_stringAlias | Data transfer object for column metadata, used for column creation and manipulation.           |
 *
 *
 */

#pragma once


// ## Default for DEBUG_RELEASE in debug mode is 1 and DEBUG_RELEASE_EXECUTE to execute operations
#if !defined(NODEBUG) && !defined(DEBUG_RELEASE)
#  define DEBUG_RELEASE 0
#  define DEBUG_RELEASE_EXECUTE( expression ) expression
#else
#  ifndef DEBUG_RELEASE_EXECUTE
#     define DEBUG_RELEASE_EXECUTE( expression ) ((void)0)
#  endif
#endif

#if DEBUG_RELEASE > 0
inline constexpr uint8_t uTailetextMarker_d = 0x01;
#endif

#include <cassert>
#include <cmath>
#include <cstring>
#include <limits>
#include <string>
#include <string_view>
#include <vector>
#include <memory>
#include <concepts>

#include "gd_compiler.h"
#include "gd_types.h"
#include "gd_variant_view.h"

#if defined( __clang__ )
   #pragma GCC diagnostic push
   #pragma clang diagnostic ignored "-Wdeprecated-enum-enum-conversion"
   #pragma clang diagnostic ignored "-Wunused-value"
   #pragma clang diagnostic ignored "-Wreorder-ctor"
   #pragma clang diagnostic ignored "-Wunused-variable"
   #pragma clang diagnostic ignored "-Wunused-but-set-variable"
#elif defined( __GNUC__ )
   #pragma GCC diagnostic push
   #pragma GCC diagnostic ignored "-Wdeprecated-enum-enum-conversion"
   #pragma GCC diagnostic ignored "-Wunused-value"
#elif defined( _MSC_VER )
   #pragma warning(push)
   #pragma warning( disable : 6387 26495 26812 )
#endif

#if defined(_WIN64) || (defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ == 8)
#  define GD_TABLE_64BIT
#endif



#ifndef _GD_TABLE_BEGIN
#define _GD_TABLE_BEGIN namespace gd { namespace table {
#define _GD_TABLE_END } }
_GD_TABLE_BEGIN
#else
_GD_TABLE_BEGIN
#endif

// ## 

struct tag_table_dto {}; ///< tag dispatcher used to indicate table dto object is used    
struct tag_table_table {}; ///< tag dispatcher used to indicate table object is used   
struct tag_table_arguments {}; ///< tag dispatcher used to indicate table arguments object is used   

/// member is used in some form, like class member variable or function
using tag_member = gd::types::tag_member;
/// tag dispatcher for speed up unnecessary assignments
struct tag_undefined {};
/// tag dispatcher used to construct object where null values are valid
using tag_null = gd::types::tag_null;
/// tag dispatcher used to construct object where null values are not valid
using tag_not_null = gd::types::tag_not_null;
/// tag dispatcher to mark to use meta information
struct tag_meta {};
/// tag dispatcher to create object with all meta data turned on
struct tag_full_meta {};
/// types are described with names (string)
struct tag_type_name {};
/// types are described with constant (integer value)
struct tag_type_constant {};
/// used in copy operations
using tag_copy = gd::types::tag_copy;
/// for convert methods
using tag_convert = gd::types::tag_convert;
/// for adjusting methods
using tag_adjust = gd::types::tag_adjust;
/// Used for functionality when value for some reason do not fit within reserved storage and need to "spill", how it spills depends on context
struct tag_spill {};
/// prepare (allocate internal buffers) table to be ready for work
struct tag_prepare {};
/// prepare internals for adding columns
struct tag_repare_to_add_column {};
/// use name in operation
using tag_name = gd::types::tag_name;
/// use alias in operation
using tag_alias = gd::types::tag_alias;
/// used when wildcard matches are done
struct tag_wildcard {};
/// tag dispatcher used for methods working with values (lenght depends on the context of method)
using tag_value = gd::types::tag_value;
/// tag dispatcher used for methods working with length (lenght depends on the context of method)
struct tag_length {};
/// tag dispatcher for range logic (range is like an area in table with start cell and end cell).
struct tag_range {};
/// tag dispatcher for measurement handling
struct tag_measurement {};
/// tag dispatcher columns are static and shared between tables, should not be modified
struct tag_static_columns {};

// ## variant related tag dispatchers

/// tag dispatcher used for methods working with variant object
struct tag_variant {};
/// tag dispatcher used for methods working with variant_view object
struct tag_variant_view {};
/// tag dispatcher used for methods working with arguments object
struct tag_arguments {};
/// tag dispatcher used for methods working with column object 
struct tag_column_variant {};

// ## tag dispatchers for sorting and searching

/// tag dispatcher used for methods working with something where the first is sorted
struct tag_first_sorted {};
/// tag dispatcher for index sort
struct tag_sort_index {};
/// tag dispatcher for selection sort
struct tag_sort_selection {};
/// tag dispatcher for bubble sort
struct tag_sort_bubble {};
/// tag dispatcher for key cache sort, keys are read once and rows are gathered in sorted order
struct tag_sort_key {};
/// tag dispatcher for some type of find logic
struct tag_find {}; 


// ## tag dispatchers for buffer and raw operations, how data is accessed

/// tag dispatcher used for buffer operations
using tag_buffer = gd::types::tag_buffer;
/// tag dispatcher direct access to memory data
using tag_raw = gd::types::tag_raw;
/// tag dispatcher do modify methods to use pointers
struct tag_pointer {};
/// tag dispatcher used for operations related to text
struct tag_text {};


// ## tag dispatchers for table structure operations

/// Operation on specified row
struct tag_row {};
/// Operation on specified column
struct tag_column {};

// ## tag dispatchers for text parsing and conversion

/// tag dispatcher used when text is sent as argument and should be parsed to extract values.
struct tag_parse {};


/// tag dispatcher used for cell operations
struct tag_cell {};
/// tag dispatcher used for column operations
struct tag_columns {};
/// tag dispatcher used for row operations
struct tag_rows {};
/// tag dispatcher used for table operations
struct tag_body {};
/// tag dispatcher used for reference operations
struct tag_reference {};

// ## C++ related tag dispatchers

using tag_variadic = gd::types::tag_variadic;

template<typename T>
concept is_table_cell = requires( const T& c ) {
   typename T::table_type;                                  // identity marker
   { c.get() } -> std::convertible_to<gd::variant_view>;
   { c.m_uRow } -> std::convertible_to<uint64_t>;
   { c.m_uColumn } -> std::convertible_to<unsigned>;
};


/** -------------------------------------------------------------------------- 
 * \brief cell address in table, supports A1 and R1C1 parsing
 * 
 * @API [name: cell_reference] [description: Excel-style cell address helper (A1/R1C1) for table cell indexing] [jump: cell_reference__]
 */
struct cell_reference
{
   cell_reference() : m_uRow(uint64_t(-1)), m_uColumn(unsigned(-1)) {}
   cell_reference( uint64_t uRow, unsigned uColumn ) : m_uRow(uRow), m_uColumn(uColumn) {}

   uint64_t row() const noexcept { return m_uRow; }    ///< zero-based row index
   unsigned column() const noexcept { return m_uColumn; } ///< zero-based column index

   bool empty() const noexcept { return m_uRow == uint64_t(-1) || m_uColumn == unsigned(-1); }

   /// convert cell_reference to A1 style string, returns empty string if cell_reference is empty
   std::string to_string_a1() const noexcept { return to_a1_s(*this); }
   /// convert cell_reference to R1C1 style string, returns empty string if cell_reference is empty
   std::string to_string_r1c1() const noexcept { return to_r1c1_s(*this); }

   static bool parse_s( std::string_view stringCellReference, cell_reference& cellreferenceValue ) noexcept {
      return parse_r1c1_s( stringCellReference, cellreferenceValue ) || parse_a1_s( stringCellReference, cellreferenceValue );
   }

   /// ------------------------------------------------------------------------
   /// parse A1 or R1C1 style cell reference, returns false if parsing fails
   static bool parse_a1_s( std::string_view stringCellReference, cell_reference& cellreferenceValue ) noexcept {
      cellreferenceValue = {};
      if( stringCellReference.empty() ) return false;

      // ## parse column letters ..............................................
      std::size_t uIndex = 0;
      uint64_t uColumnOneBased = 0;
      while( uIndex < stringCellReference.size() )
      {
         char iCharacter = stringCellReference[uIndex];
         if( iCharacter >= 'a' && iCharacter <= 'z' ) iCharacter = static_cast<char>( iCharacter - 'a' + 'A' );
         if( iCharacter < 'A' || iCharacter > 'Z' ) break;

         const uint64_t uDigit = static_cast<uint64_t>(iCharacter - 'A' + 1);
         if( uColumnOneBased > ( std::numeric_limits<uint64_t>::max() - uDigit ) / 26ULL ) return false;
         uColumnOneBased = (uColumnOneBased * 26ULL) + uDigit;
         ++uIndex;
      }

      if( uIndex == 0 || uIndex >= stringCellReference.size() ) return false;

      // ## parse row number ..................................................
      uint64_t uRowOneBased = 0;
      while( uIndex < stringCellReference.size() )
      {
         const char iCharacter = stringCellReference[uIndex];
         if( iCharacter < '0' || iCharacter > '9' ) return false;

         const uint64_t uDigit = static_cast<uint64_t>(iCharacter - '0');
         if( uRowOneBased > ( std::numeric_limits<uint64_t>::max() - uDigit ) / 10ULL ) return false;
         uRowOneBased = (uRowOneBased * 10ULL) + uDigit;
         ++uIndex;
      }

      // ## Validation of row and column numbers .............................
      if( uRowOneBased == 0 || uColumnOneBased == 0 ) return false;
      if( (uColumnOneBased - 1ULL) > static_cast<uint64_t>( (std::numeric_limits<unsigned>::max)() ) ) return false;

      cellreferenceValue = { uRowOneBased - 1ULL, static_cast<unsigned>(uColumnOneBased - 1ULL) };
      return true;
   }

   /// ------------------------------------------------------------------------
   /// parse R1C1 style cell reference, returns false if parsing fails
   static bool parse_r1c1_s( std::string_view stringCellReference, cell_reference& cellreferenceValue ) noexcept {
      cellreferenceValue = {}; // reset to empty
      if( stringCellReference.size() < 4 ) return false;

      // R1C1 style cell reference, starts with R or r, followed by row number, then C or c, followed by column number
      auto to_upper_ = []( char iCharacter ) -> char {
         if( iCharacter >= 'a' && iCharacter <= 'z' ) return static_cast<char>( iCharacter - 'a' + 'A' );
         return iCharacter;
      };

      // ## parse R1C1 style cell reference ..................................
      std::size_t uIndex = 0;
      if( to_upper_(stringCellReference[uIndex]) != 'R' ) return false;
      ++uIndex;

      // ## parse row number..................................................
      uint64_t uRowOneBased = 0; // row number is 1 based, so 0 is invalid
      while( uIndex < stringCellReference.size() )
      {
         const char iCharacter = stringCellReference[uIndex];
         if( iCharacter < '0' || iCharacter > '9' ) break;
         const uint64_t uDigit = static_cast<uint64_t>(iCharacter - '0');
         if( uRowOneBased > ( std::numeric_limits<uint64_t>::max() - uDigit ) / 10ULL ) return false;
         uRowOneBased = (uRowOneBased * 10ULL) + uDigit;
         ++uIndex;
      }

      if( uRowOneBased == 0 || uIndex >= stringCellReference.size() || to_upper_(stringCellReference[uIndex]) != 'C' ) return false;
      ++uIndex;
      if( uIndex >= stringCellReference.size() ) return false;

      // ## parse column number ..............................................
      uint64_t uColumnOneBased = 0; // column number is 1 based, so 0 is invalid
      while( uIndex < stringCellReference.size() )
      {
         const char iCharacter = stringCellReference[uIndex];
         if( iCharacter < '0' || iCharacter > '9' ) return false;
         const uint64_t uDigit = static_cast<uint64_t>(iCharacter - '0');
         if( uColumnOneBased > ( std::numeric_limits<uint64_t>::max() - uDigit ) / 10ULL ) return false;
         uColumnOneBased = (uColumnOneBased * 10ULL) + uDigit;
         ++uIndex;
      }

      // ## Validation of row and column numbers
      if( uColumnOneBased == 0 ) return false;
      if( (uColumnOneBased - 1ULL) > static_cast<uint64_t>( (std::numeric_limits<unsigned>::max)() ) ) return false;

      cellreferenceValue = { uRowOneBased - 1ULL, static_cast<unsigned>(uColumnOneBased - 1ULL) }; // convert to zero based
      return true;
   }

   /// ------------------------------------------------------------------------
   /// parse A1 or R1C1 style cell reference, returns empty cell_reference if parsing fails
   static cell_reference parse_s( std::string_view stringCellReference ) noexcept {
      cell_reference cellreferenceValue;
      if( parse_s( stringCellReference, cellreferenceValue ) ) return cellreferenceValue;
      return {};
   }

   /// ------------------------------------------------------------------------
   /// parse A1 style cell reference, returns empty cell_reference if parsing fails
   static cell_reference parse_a1_s( std::string_view stringCellReference ) noexcept {
      cell_reference cellreferenceValue;
      if( parse_a1_s( stringCellReference, cellreferenceValue ) ) return cellreferenceValue;
      return {};
   }

   /// ------------------------------------------------------------------------
   /// parse R1C1 style cell reference, returns empty cell_reference if parsing fails
   static cell_reference parse_r1c1_s( std::string_view stringCellReference ) noexcept {
      cell_reference cellreferenceValue;
      if( parse_r1c1_s( stringCellReference, cellreferenceValue ) ) return cellreferenceValue;
      return {};
   }

   /// ------------------------------------------------------------------------
   /// convert cell_reference to A1 style string, returns empty string if cell_reference is empty
   static std::string to_a1_s( cell_reference cell_ ) noexcept {
      if(cell_.empty()) return {};
      std::string stringResult;
      uint64_t uColumn = static_cast<uint64_t>(cell_.column()) + 1;
      while(uColumn > 0) {
         --uColumn;
         stringResult.insert(stringResult.begin(), static_cast<char>('A' + uColumn % 26));
         uColumn /= 26;
      }
      return stringResult + std::to_string(cell_.row() + 1);
   }

   /// ------------------------------------------------------------------------
   /// convert cell_reference to R1C1 style string, returns empty string if cell_reference
   static std::string to_r1c1_s(cell_reference cell_) noexcept {
      if(cell_.empty()) return {};
      return "R" + std::to_string(cell_.row() + 1) + "C" + std::to_string(cell_.column() + 1);
   }


   uint64_t m_uRow;    ///< zero based row index
   unsigned m_uColumn; ///< zero based column index
};

namespace literals {
   inline cell_reference operator ""_a1( const char* pbszCellReference, std::size_t uLength ) noexcept {
      return cell_reference::parse_a1_s( std::string_view{ pbszCellReference, uLength } );
   }

   inline cell_reference operator ""_r1c1( const char* pbszCellReference, std::size_t uLength ) noexcept {
      return cell_reference::parse_r1c1_s( std::string_view{ pbszCellReference, uLength } );
   }
}


/** --------------------------------------------------------------------------
 * \brief wrapper for cell objects owned by table
 *
 * @API [name: cell] [description: wrapper for cell objects owned by table] [jump: cell__]
 */
template<typename TABLE> 
struct cell
{
   using table_type = TABLE;   // identity marker required by is_table_cell

   // ## construction --------------------------------------------------------
   cell(): m_ptable(nullptr), m_uRow(0), m_uColumn(0)  {}
   cell( TABLE* ptable, uint64_t uRow, unsigned uColumn ): m_ptable(ptable), m_uRow(uRow), m_uColumn(uColumn) { assert( m_ptable != nullptr ); assert( m_uRow < m_ptable->get_row_count() ); assert( m_uColumn < m_ptable->get_column_count() ); }

   cell(const cell&) = default;

   // ## assignment, all versions write the value to the table ---------------

   // value-copy assignment: write through to the table
   cell& operator=(const cell& o) {
      m_ptable->cell_set(m_uRow, m_uColumn, o.get(), tag_convert{});
      return *this;
   }

   cell& operator=( const gd::variant_view& variantviewValue ) { m_ptable->cell_set( m_uRow, m_uColumn, variantviewValue, tag_convert{} ); return *this; }
   cell& operator=( std::initializer_list<gd::variant_view> listValue ) {
      unsigned uColumn = m_uColumn;
      for( const auto& v_ : listValue ) m_ptable->cell_set( m_uRow, uColumn++, v_, tag_convert{} );
      return *this;
   }

   template<typename CELL>
      requires is_table_cell<CELL>
   cell& operator=( const CELL& o ) { m_ptable->cell_set( m_uRow, m_uColumn, o.get(), tag_convert{}); return *this; }

   operator bool() const      { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator int8_t() const    { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator int16_t() const   { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator int32_t() const   { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator int64_t() const   { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator uint8_t() const   { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator uint16_t() const  { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator uint32_t() const  { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator uint64_t() const  { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator float()  const    { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator double() const    { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator void*() const     { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator const char*() const { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
#if defined(__cpp_char8_t)
   operator const char8_t*() const { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
#endif
   operator const wchar_t*() const { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   operator const unsigned char*() const { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }

   operator std::string() const { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ).as_string(); }
   operator std::wstring() const { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ).as_wstring(); }
   operator std::string_view() const { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ).as_string_view(); }

   gd::variant_view get() const { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }
   gd::variant_view as_variant_view() const { return m_ptable->cell_get_variant_view(m_uRow, m_uColumn); }
   gd::variant as_variant( const std::string_view& stringType );
   gd::variant as_variant( unsigned uType );

   std::string as_string() const { return m_ptable->cell_get_variant_view(m_uRow, m_uColumn).as_string(); }

   cell_reference as_reference() const { return cell_reference(m_uRow, m_uColumn); }

   cell& set_null()           { m_ptable->cell_set_null( m_uRow, m_uColumn ); return *this; }
   cell& set_not_null()       { m_ptable->cell_set_not_null( m_uRow, m_uColumn ); return *this; }
   bool is_null() const       { return m_ptable->cell_is_null(m_uRow, m_uColumn); }

   
   //operator gd::variant_view() const { return m_ptable->cell_get_variant_view( m_uRow, m_uColumn ); }

   TABLE* m_ptable;		   ///< table pointer rows acts as a container for cell
   uint64_t m_uRow;        ///< index to row for cell
   unsigned m_uColumn;     ///< index to column for cell
};

/// return cell value as variant with specified type
template<typename TABLE> 
gd::variant cell<TABLE>::as_variant( const std::string_view& stringType ) {
   unsigned uType = gd::types::type_g( stringType );
   return as_variant( uType );
}

/// return cell value as variant with specified type
template<typename TABLE> 
gd::variant cell<TABLE>::as_variant( unsigned uType ) {
   gd::variant_view variantviewValue = m_ptable->cell_get_variant_view( m_uRow, m_uColumn );
   gd::variant variantConvertTo;
   variantviewValue.convert_to( uType, variantConvertTo );
   return variantConvertTo;
}



/**
 * \brief wrapper for column objects owned by table
 *
 *
 */
template<typename TABLE> 
struct columns
{
   using iterator = typename TABLE::column_iterator;
   using const_iterator = typename TABLE::column_const_iterator;
   using value_type = typename TABLE::column_value_type;
   using reference = value_type&;
   using const_reference = const value_type&;
   using iterator_category = std::random_access_iterator_tag;

// ## construction -------------------------------------------------------------

   columns(): m_ptable(nullptr) {}
   columns( TABLE* ptable ): m_ptable(ptable) {}
   ~columns() {}

   reference operator[]( std::size_t uIndex ) { return m_ptable->column_get( uIndex ); }
   const_reference& operator[]( std::size_t uIndex ) const { return m_ptable->column_get( uIndex ); }

   iterator        begin() { return m_ptable->column_begin(); }
   iterator        end() { return m_ptable->column_end(); }
   const_iterator  begin() const { return m_ptable->column_begin(); }
   const_iterator  end() const { return m_ptable->column_end(); }
   const_iterator  cbegin() const { return m_ptable->column_begin(); }
   const_iterator  cend() const { return m_ptable->column_end(); }

   std::size_t size() const { return m_ptable->column_size(); }
   bool empty() const { return m_ptable->column_empty(); }

// ## attributes
   TABLE* m_ptable;		   ///< table pointer columns acts as a container for
};


/**
 * \brief wraps a single row in table
 *
 *
 */
template<typename TABLE> 
struct row
{
   // ## construction -------------------------------------------------------------

   row() : m_ptable( nullptr ) {}
   row( TABLE* ptable, uint64_t uRow ): m_uRow(uRow), m_ptable(ptable) {}
   ~row() {}

   cell<TABLE> operator[]( uint32_t uIndex ) { return cell<TABLE>( m_ptable, m_uRow, uIndex ); }
   cell<TABLE> operator[]( const std::string_view& stringName ) const { return cell<TABLE>( m_ptable, m_uRow, m_ptable->column_get_index(stringName) ); }

   uint64_t get_row() const { return m_uRow; }

   gd::variant_view cell_get_variant_view( unsigned uIndex ) const { return m_ptable->cell_get_variant_view( m_uRow, uIndex ); }
   gd::variant_view cell_get_variant_view( const std::string_view& stringName ) const { return m_ptable->cell_get_variant_view( m_uRow, stringName ); }
   std::vector< gd::variant_view > cell_get_variant_view() const { return m_ptable->cell_get_variant_view( m_uRow ); }

   void cell_set( unsigned uColumn, const gd::variant_view& variantviewValue ) { m_ptable->cell_set( m_uRow, uColumn, variantviewValue ); }
   void cell_set( const std::string_view& stringName, const gd::variant_view& variantviewValue ) { m_ptable->cell_set( m_uRow, stringName, variantviewValue ); }
   void cell_set( unsigned uColumn, const gd::variant_view& variantviewValue, tag_convert ) { m_ptable->cell_set( m_uRow, uColumn, variantviewValue, tag_convert{} ); }
   void cell_set( const std::string_view& stringName, const gd::variant_view& variantviewValue, tag_convert ) { m_ptable->cell_set( m_uRow, stringName, variantviewValue, tag_convert{} ); }

   size_t size() const { return m_ptable->get_column_count(); }

   // ## attributes
   uint64_t m_uRow;     ///< active row index 
   TABLE* m_ptable;		///< table pointer rows acts as a container for
};




/**
 * \brief wrapper for rows objects owned by table
 *
@code
gd::table::table_column_buffer read()  
{
   gd::table::table_column_buffer table( 2 );
   table.column_add( { {"int16", 0, "level"},
                       {"uint64", 0, "id"},
                       {"int32", 0, "birth_time_step"},
                       {"int32", 0, "death_time_step"},
                       {"int32", 0, "body_type_id"},
                       {"int32", 0, "graph_id"},
                       {"int32", 0, "trajectory"} }, gd::table::tag_type_name{} );
   table.prepare();

   table.row_add( {0,0,0,0,0,0,0}, gd::table::tag_convert() );
   table.row_add( {1,1,1,1,1,1,1}, gd::table::tag_convert() );

   return table;
}



TEST_CASE( "Test memory", "[table]" ) {
   auto table = read();
   for( auto it : table.rows() )
   {
      it[3] = 5;
      int32_t i = it[3];

      i = it["birth_time_step"];
      i = i + 1;
      it["birth_time_step"] = i;
   }
}

@endcode
 *
 */
template<typename TABLE> 
struct rows
{
   using iterator = typename TABLE::row_iterator;
   using const_iterator = typename TABLE::row_const_iterator;
   using value_type = typename TABLE::row_value_type;
   using iterator_category = std::random_access_iterator_tag;

// ## construction -------------------------------------------------------------

   rows(): m_ptable(nullptr) {}
   rows( TABLE* ptable ): m_ptable(ptable) {}
   ~rows() {}

   value_type operator[]( std::size_t uIndex ) { return m_ptable->row_get( uIndex, tag_cell{} ); }
   const value_type operator[]( std::size_t uIndex ) const { return m_ptable->row_get( uIndex, tag_cell{} ); }

   iterator        begin() { return m_ptable->row_begin(); }
   iterator        end() { return m_ptable->row_end(); }
   const_iterator  begin() const { return m_ptable->row_begin(); }
   const_iterator  end() const { return m_ptable->row_end(); }
   const_iterator  cbegin() const { return m_ptable->row_begin(); }
   const_iterator  cend() const { return m_ptable->row_end(); }

   std::size_t size() const { return m_ptable->row_size(); }
   bool empty() const { return m_ptable->row_empty(); }

// ## attributes
   TABLE* m_ptable;		   ///< table pointer rows acts as a container for
};


/** ---------------------------------------------------------------------------
 * @brief range object works on a range area in table
 *
 * range holds top left and bottom right position.
 @CLASS [tag:range] [pattern: value] [summary: range object works on a range area in table] [jump: range__] */
struct range
{
   // ## iterators ---------------------------------------------------------------

   // Iterator for rows in the range
   struct row_iterator
   {
      row_iterator( uint64_t uRow, const range* prange ) : m_uRow{uRow}, m_prange{prange} {}

      uint64_t operator*() const { return m_uRow; }
      row_iterator& operator++() { ++m_uRow; return *this; }
      bool operator!=( const row_iterator& o ) const { return m_uRow != o.m_uRow; }

      uint64_t m_uRow;
      const range* m_prange;

   };

   // Range for rows in the range
   struct row_range
   {
      row_range( const range* prange ) : m_prange{prange} {}
      row_iterator begin() const { return row_iterator( m_prange->m_uRow1, m_prange ); }
      row_iterator end() const { return row_iterator( m_prange->m_uRow2 + 1, m_prange ); }

      const range* m_prange; ///< pointer to range object
   };

   // Iterator for all cells in the range
   struct cell_iterator
   {
      cell_iterator( uint64_t uRow, uint32_t uColumn, const range* prange ) : m_uRow{uRow}, m_uColumn{uColumn}, m_prange{prange} {}

      struct cell { uint64_t row; uint32_t column; };
      cell operator*() const { return {m_uRow, m_uColumn}; }

      cell_iterator& operator++() {
         ++m_uColumn;
         if( m_uColumn > m_prange->m_uColumn2 ) { m_uColumn = m_prange->m_uColumn1; ++m_uRow; }
         return *this;
      }

      bool operator!=( const cell_iterator& o ) const {  return m_uRow != o.m_uRow || m_uColumn != o.m_uColumn; }

      uint64_t m_uRow;
      uint32_t m_uColumn;
      const range* m_prange;
   };

   // Range for all cells in the range
   struct cell_range
   {
      cell_range( const range* prange ) : m_prange{prange} {}
      cell_iterator begin() const {return cell_iterator( m_prange->m_uRow1, m_prange->m_uColumn1, m_prange ); }
      cell_iterator end() const { return cell_iterator( m_prange->m_uRow2 + 1, m_prange->m_uColumn1, m_prange ); }
      const range* m_prange;
   };

// ## construction ------------------------------------------------------------
   range() {}
   range( tag_null ) { clear(); }
   range( uint32_t uColumn, tag_columns ) : m_uColumn1{uColumn}, m_uColumn2{uColumn} {}
   range( uint64_t uRow, tag_rows ) : m_uRow1{uRow}, m_uRow2{uRow} {}
   range( uint64_t uRow, unsigned uColumn ) : m_uRow1{ uRow }, m_uColumn1{ uColumn }, m_uRow2{ (uint64_t)-1 }, m_uColumn2{ (unsigned)-1 } {}
   range( uint64_t uRow1, unsigned uColumn1, uint64_t uRow2, unsigned uColumn2 ) : m_uRow1{ uRow1 }, m_uColumn1{ uColumn1 }, m_uRow2{ uRow2 }, m_uColumn2{ uColumn2 } {}

   range( uint64_t uRow1, uint64_t uRow2, tag_rows ) : m_uRow1{ uRow1 }, m_uColumn1{ (unsigned)-1 }, m_uRow2{ uRow2 }, m_uColumn2{ (unsigned)-1 } { assert( uRow1 <= uRow2 ); }
   range( std::pair<uint64_t, uint64_t> pairRows, tag_rows ) : m_uRow1{ pairRows.first }, m_uColumn1{ (unsigned)-1 }, m_uRow2{ pairRows.second }, m_uColumn2{ (unsigned)-1 } { assert( pairRows.first <= pairRows.second ); }

   range( const range& o ) = default;
   range& operator=( const range& o ) = default;

   ~range() {}


// ## operator ----------------------------------------------------------------
   bool operator==( const range& o ) const noexcept { return m_uRow1 == o.m_uRow1 && m_uRow2 == o.m_uRow2 && m_uColumn1 == o.m_uColumn1 && m_uColumn2 == o.m_uColumn2; }
   bool operator!=( const range& o ) const noexcept { return !(*this == o); }

// ## methods -----------------------------------------------------------------
   uint64_t r1() const noexcept { return m_uRow1; }
   uint64_t c1() const noexcept { return m_uColumn1; }
   uint64_t r2() const noexcept { return m_uRow2; }
   uint64_t c2() const noexcept { return m_uColumn2; }
   void r1( uint64_t uRow ) { m_uRow1 = uRow; }
   void r2( uint64_t uRow ) { m_uRow2 = uRow; }
   void r1( int64_t iRow ) { m_uRow1 = (uint64_t)iRow; }
   void r2( int64_t iRow ) { m_uRow2 = (uint64_t)iRow; }
   void c1( uint32_t uColumn ) { m_uColumn1 = uColumn; }
   void c2( uint32_t uColumn ) { m_uColumn2 = uColumn; }


   uint64_t top() const noexcept { return m_uRow1; }
   void top( uint64_t uRow ) { m_uRow1 = uRow; }
   uint64_t bottom() const noexcept { return m_uRow2; }
   void bottom( uint64_t uRow ) { m_uRow2 = uRow; }
   uint32_t left() const noexcept { return m_uColumn1; }
   void left( uint32_t uColumn ) { m_uColumn1 = uColumn; }
   uint32_t right() const noexcept { return m_uColumn2; }
   void right( uint32_t uColumn ) { m_uColumn2 = uColumn; }

   uint64_t height() const noexcept { assert( empty() == false ); return (m_uRow2 - m_uRow1) + 1; }
   uint32_t width() const noexcept { assert( empty() == false ); return (m_uColumn2 - m_uColumn1) + 1; }

   void rows( uint64_t uRow1, uint64_t uRow2 ) { m_uRow1 = uRow1; m_uRow2 = uRow2; }
   void columns( uint32_t uColumn1, uint32_t uColumn2 ) { m_uColumn1 = uColumn1; m_uColumn2 = uColumn2; }

   bool is_r2() const { return m_uRow2 != uint64_t(-1); }

   void clear() { m_uRow1 = uint64_t(-1); m_uRow2 = uint64_t(-1); m_uColumn1 = uint32_t(-1); m_uColumn2 = uint32_t(-1); }
   /// check if range is empty
   bool empty() const noexcept { return m_uRow1 == uint64_t(-1); }
   /// count of cells in range
   uint64_t count() const { return empty() ? 0 : height() * width(); }

   /// normalize range so that row1 is always <= row2 and column1 is always <= column2
   void normalize() {
      if( m_uRow2 < m_uRow1 ) std::swap( m_uRow1, m_uRow2 );
      if( m_uColumn2 < m_uColumn1 ) std::swap( m_uColumn1, m_uColumn2 );
   }

   /// check if specified cell is in range
   /// returns true if cell is in range
   bool contains( uint64_t uRow, uint32_t uColumn ) const noexcept { return uRow >= m_uRow1 && uRow <= m_uRow2 &&  uColumn >= m_uColumn1 && uColumn <= m_uColumn2; }

   /// check if specified range intersects with this range
   /// returns true if ranges overlap
   /// Intersect is defined as having at least one cell in common.
   bool intersects( const range& o ) const noexcept { return m_uRow1 <= o.m_uRow2 && m_uRow2 >= o.m_uRow1 && m_uColumn1 <= o.m_uColumn2 && m_uColumn2 >= o.m_uColumn1; }

   /// check if range is a single cell
   bool is_single_cell() const noexcept { return m_uRow1 == m_uRow2 && m_uColumn1 == m_uColumn2; }

   /// get range of rows
   row_range rows() const { return row_range( this ); }
   /// get range of cells
   cell_range cells() const { return cell_range( this ); }


/** \name DEBUG
*///@{

//@}

// ## attributes --------------------------------------------------------------
   uint64_t m_uRow1 = uint64_t(-1);   ///< top left row index
   uint32_t m_uColumn1 = uint32_t(-1);///< top left column index
   uint64_t m_uRow2 = uint64_t(-1);   ///< bottom right row index
   uint32_t m_uColumn2 = uint32_t(-1);///< bottom right column index
// ## free functions ----------------------------------------------------------

};


/** ===========================================================================
 * \brief Represents a page of rows in a table, supporting paging operations.
 *
 * The page struct is used to manage a logical "page" of rows within a table, 
 * including information about the page index, page size, header and footer rows, 
 * and the total number of rows. It provides methods to navigate between pages, 
 * retrieve page boundaries, and manage page flags.
 *
 * Flags can be used to mark special page behaviors, such as absolute (header) pages 
 * or pages that include all rows. The struct also provides utility functions to 
 * calculate the first and last row indices for the current page, and to determine 
 * the total number of pages available.
 *
 * Example usage:
 * \code
 * gd::table::page p(0, 100, 2, 2, 1000);
 * uint64_t firstRow = p.first();
 * uint64_t lastRow = p.last();
 * p.next();
 * \endcode
 */
struct page
{
   enum enumFlags
   {
      eFlagNone     = 0x00, ///< no flags
      eFlagAbsolute = 0x01, ///< header page
      eFlagAll      = 0x02, ///< take all rows from page positions
   };
// ## construction ------------------------------------------------------------
   page() {}
   
   page( uint64_t uPage, uint64_t uPageSize) : m_uPage{ uPage }, m_uPageSize{ uPageSize }, m_uHeader{ 0 }, m_uFooter{ 0 } {}
   page( uint64_t uPage, uint64_t uPageSize, uint64_t uHeader, uint64_t uFooter) : m_uPage{ uPage }, m_uPageSize{ uPageSize }, m_uHeader{ uHeader }, m_uFooter{ uFooter } {}
   page(uint64_t uPage, uint64_t uPageSize, uint64_t uHeader, uint64_t uFooter, uint64_t uRowCount) : m_uPage{ uPage }, m_uPageSize{ uPageSize }, m_uHeader{ uHeader }, m_uFooter{ uFooter }, m_uRowCount{ uRowCount } {}
   // copy
   page(const page& o) { common_construct(o); }
   // assign
   page& operator=(const page& o) { common_construct(o); return *this; }

   ~page() {}
   // common copy
   void common_construct(const page& o) {
      m_uPage     = o.m_uPage;
      m_uPageSize = o.m_uPageSize;
      m_uHeader   = o.m_uHeader;
      m_uFooter   = o.m_uFooter;
      m_uRowCount = o.m_uRowCount;
   }

// ## operator ----------------------------------------------------------------
   page& operator++() { m_uPage += 1; return *this; }
   page& operator--() { assert( m_uPage > 0 ); m_uPage -= 1; return *this; }

// ## methods -----------------------------------------------------------------
   bool is_all() const noexcept { return ( m_uFlags & eFlagAll ) != 0; }
   bool is_end_of_table() const noexcept { return ( m_uPage >= get_page_count() ); } ///< check if page is end of table
   bool isEOF() const noexcept { return ( m_uPage >= get_page_count() ); } ///< check if page is end of table (EOF)

   uint64_t get_page() const noexcept           { return m_uPage; }
   uint64_t get_page_size() const noexcept      { return m_uPageSize; }
   uint64_t get_header() const noexcept         { return m_uHeader; }
   uint64_t get_footer() const noexcept         { return m_uFooter; }
   uint64_t get_row_count() const noexcept      { return m_uRowCount - (m_uFooter + m_uFooter); }
   void     set_page( uint64_t uPage )          { m_uPage = uPage; }
   void     set_page_size( uint64_t uPageSize ) { m_uPageSize = uPageSize; }
   void     set_header( uint64_t uHeader )      { m_uHeader = uHeader; }
   void     set_footer( uint64_t uFooter )      { m_uFooter = uFooter; }
   void     set_row_count(uint64_t uRowCount)   { m_uRowCount = uRowCount; }

   void     set_flags(uint64_t uSet, uint64_t uClear) { m_uFlags |= uSet; m_uFlags &= ~uClear; }
   void     set_flags(uint64_t uFlags) { m_uFlags = uFlags; }

   void set_page(uint64_t uPage, uint64_t uPageSize, uint64_t uHeader, uint64_t uFooter) { m_uPage = uPage; m_uPageSize = uPageSize; m_uHeader = uHeader; m_uFooter = uFooter; }

   uint64_t first() const noexcept { return m_uPage * m_uPageSize; } ///< first row in page
   uint64_t last() const noexcept { return first() + m_uPageSize - 1; } ///< last row in page

   /// go to next page in table, (sets page to next page in table)
   bool next() { if( m_uPage < get_page_count() ) { m_uPage++; return true; } return false; }
   /// got to last page in table, (sets page to last page in table)
   void goto_last_page() { m_uPage = get_page_count(); }
   /// go to first page in table (sets page to first page in table)
   void goto_first_page() { m_uPage = 0; }

   /// get number of pages available for table
   uint64_t get_page_count() const noexcept;


// ## attributes --------------------------------------------------------------
   uint64_t m_uFlags    = eFlagNone;///< flags used to customize page behaviour
   uint64_t m_uPage     = 0;        ///< Index for page
   uint64_t m_uPageSize = 0;        ///< Number of rows in each page
   uint64_t m_uHeader   = 0;        ///< Number of rows in header
   uint64_t m_uFooter   = 0;        ///< last column in page
   uint64_t m_uRowCount = 0;        ///< Number of rows for table page is working on

};

inline uint64_t page::get_page_count() const noexcept {                                            assert( m_uPageSize != 0 ); 
   const uint64_t uRowCount = get_row_count();
   if(m_uPageSize == 0 || uRowCount == 0) return 1;
   return (uRowCount + m_uPageSize - 1) / m_uPageSize;
}



/**
 * @brief Used for columns without name
*/
constexpr const char* pbszNoName_g = "";


/** ===========================================================================
 * \brief keep constant strings in one single buffer
 * 
 * Useful for names that do not change like column names in tables
 * 
 * With **names** it is possible to store offset position to name. Suitable when you
 * do not want to create simple classes that only has primitive type members.
 * You can then copy/move this memory around without the need to do internal heap
 * allocations.
 * But be aware that to get the actual name you need to combine offset position stored
 * in a member with the **names** buffer.
 * 
 * When owner class is destroyed names object is destroyed and offset positions
 * used for that names object do not work anymore.
 * 
 * @note Note that names is not used to store huge amounts of names or very large
 * texts. Total size for all names stored in names should fit in buffer with max size
 * of 64K.
 * 
 * *buffer format, how name is stored in memory `0` = zero terminator*
 * 'SSname1_value0SSname2_value0SSname3_value0SSname4_value0'
 * - SS = length is stored in two bytes as `unsigned short` 
 * - nameX-value = name text as utf8
 * - 0 = zero terminator
 * 
 */
struct names
{
   names(): m_uSize{0}, m_uMaxSize{0}, m_pbBufferNames{nullptr} {}
   names( const names& o ) noexcept : m_uSize{0}, m_uMaxSize{0}, m_pbBufferNames{nullptr} {
      reserve( m_uMaxSize );
      m_uSize = o.m_uSize;
      memcpy( m_pbBufferNames, o.m_pbBufferNames, m_uSize );
   }
   names( names&& o ) noexcept {
      m_uSize = o.m_uSize;
      m_uMaxSize = o.m_uMaxSize;
      m_pbBufferNames = o.m_pbBufferNames;
      o.m_pbBufferNames = nullptr;
   }
   names& operator=( const names& o ) { 
      delete [] m_pbBufferNames;
      m_pbBufferNames = nullptr;
      m_uMaxSize = 0;
      reserve( o.m_uSize );
      memcpy( m_pbBufferNames, o.m_pbBufferNames, o.m_uSize );
      m_uSize = o.m_uSize;
      return *this; 
   }
   names& operator=( names&& o ) noexcept { 
      m_uSize = o.m_uSize;
      m_uMaxSize = o.m_uMaxSize;
      m_pbBufferNames = o.m_pbBufferNames;
      o.m_pbBufferNames = nullptr;
      return *this; 
   }
   ~names() { delete [] m_pbBufferNames; }

   operator const char* () const { return m_pbBufferNames; }

   /// Add name to names, returns offset position to added name
   uint16_t add( const std::string_view& stringName );
   /// Get name at offset position as std::string_view
   std::string_view get( unsigned uOffset ) const { return get_name_s( m_pbBufferNames, uOffset ); }
   /// Get last used position in internal buffer
   uint16_t last_position() const noexcept { return m_uSize; }
   /// Returns true if no names exists, false if there are names
   bool empty() const noexcept { return m_pbBufferNames == nullptr; }
   /// Reserve memory to store names 
   void reserve( unsigned uSize );
   /// Resize internal buffer, existing names are kept
   void resize(unsigned uSize) { assert( uSize < 0xf000 ); if(uSize > m_uMaxSize) { reserve(uSize); }  m_uSize = (uint16_t)uSize; }
   /// Free allocated memory and reset members
   void clear() {
      delete [] m_pbBufferNames; 
      m_uSize = 0; m_uMaxSize = 0; m_pbBufferNames = nullptr;
   }

   /// total size for all names in buffer, to make it more compatible with stl
   size_t size() const noexcept { assert(m_uSize < 0xf000); return (size_t)m_uSize; }
   /// access internal buffer
   char* data() const noexcept { return m_pbBufferNames; }

   
   uint16_t m_uSize;       ///< Number of bytes used in buffer
   unsigned m_uMaxSize;    ///< total buffer size in bytes
   char* m_pbBufferNames;  ///< buffer where names are stored

   /// How much to grow buffer if more memory is needed
   static const unsigned m_uBufferGrowBy_s = 256;

   /// get name from offset in buffer 
   static std::string_view get_name_s( const char* pbBuffer, unsigned uOffset ) { assert( uOffset < 0x90000 ); // realistic ?
      return std::string_view( pbBuffer + uOffset, *(uint16_t*)(pbBuffer + (uOffset - sizeof(uint16_t))) ); 
   }
};

/**
 * \brief reference store blob data, binary or string
 *
 * Note that reference and references work together and they use a trick to minimize
 * memory allocations. `references` stores a list of reference object and data in same
 * allocated memory block. The first part in memory block is data used by reference object
 * and after comes the data.
 * memory block - [reference... data...]
 */
struct reference
{
   // ## construction -------------------------------------------------------------

   reference(): m_iReferenceCount(-1), m_uType(0), m_uSize(0), m_uLength(0), m_uCapacity(0) {}
   reference( unsigned uType, unsigned uSize ): m_iReferenceCount(1), m_uType(uType), m_uLength(uSize), m_uSize(uSize), m_uCapacity(uSize) {}
   reference( unsigned uType, unsigned uLength, unsigned uSize ): m_iReferenceCount(1), m_uType(uType), m_uLength(uLength), m_uSize(uSize), m_uCapacity(uSize) { assert(uLength <= uSize); }

   ~reference() {}

   /// return references (users) of data
   unsigned ctype() const noexcept { return m_uType; }
   unsigned length() const noexcept { return m_uLength; }
   unsigned size() const noexcept { return m_uSize; }
   unsigned capacity() const noexcept { return m_uCapacity; }

   int reference_count() const noexcept { return m_iReferenceCount; }
   void add_reference() { m_iReferenceCount++; }
   void release() { m_iReferenceCount--; }

   uint8_t* data() const { return (uint8_t*)this + sizeof(reference); }
   uint8_t* data_this() const { return (uint8_t*)this; }
   uint8_t* data_end() const { return (uint8_t*)this + sizeof(reference) + length(); }
   uint8_t* data_end( unsigned uOffset ) const { return (uint8_t*)this + sizeof(reference) + length() + uOffset; }
   unsigned data_size() const { return sizeof(reference) + size(); }

   void set_size( unsigned uSize ) { assert( uSize <= m_uCapacity ); m_uSize = uSize; }

   std::byte* read( const std::byte* pBuffer ) {                                                   assert( pBuffer != nullptr );
      const std::byte* p_ = pBuffer;
      m_iReferenceCount = *(decltype( m_iReferenceCount )*)p_; p_ += sizeof(m_iReferenceCount);
      m_uType = *(decltype( m_uType )*)p_;      p_ += sizeof(m_uType);
      m_uLength = *(decltype( m_uLength )*)p_;  p_ += sizeof(m_uLength);
      m_uSize = *(decltype( m_uSize )*)p_;      p_ += sizeof(m_uSize);
      m_uCapacity = *(decltype( m_uCapacity )*)p_; p_ += sizeof(m_uCapacity);
      memcpy(data(), p_, size());               p_ += size();
      return (std::byte*)p_;
   }

   std::byte* write( std::byte* pBuffer ) const {                                                  assert( pBuffer != nullptr );
      std::byte* p_ = pBuffer;
      *(decltype( m_iReferenceCount )*)p_ = m_iReferenceCount; p_ += sizeof(m_iReferenceCount);
      *(decltype( m_uType )*)p_ = m_uType;      p_ += sizeof(m_uType);
      *(decltype( m_uLength )*)p_ = m_uLength;  p_ += sizeof(m_uLength);
      *(decltype( m_uSize )*)p_ = m_uSize;      p_ += sizeof(m_uSize);
      *(decltype( m_uCapacity )*)p_ = m_uCapacity; p_ += sizeof(m_uCapacity);
      memcpy(p_, data(), size());               p_ += size();
      return p_;
   }

   std::byte* serialize( std::byte* pBuffer, bool bSave ) {                                        assert( pBuffer != nullptr );
      if( bSave ) {
         return write( pBuffer );
      }
      else {
         return read( pBuffer );
      }
   }

   uint64_t serialize_size() const {
      return sizeof(m_iReferenceCount) + sizeof(m_uType) + sizeof(m_uLength) + sizeof(m_uSize) + sizeof(m_uCapacity) + size();
   }


   // ## attributes
   int m_iReferenceCount;  ///< reference counter
   unsigned m_uType;		   ///< Type of value that is store, @see:
   unsigned m_uLength;     ///< Work length for value, for example this will show string length (differs from needed allocation size)
   unsigned m_uSize;       ///< item size 
   unsigned m_uCapacity;   ///< max buffer size (capacity to store memory for this reference)


#if DEBUG_RELEASE > 0
   /// check internal state, throws if there are some error
   void assert_valid_d() const;
   std::string dump_d() const;
   /// clone working buffer to clone buffer used to check for unwanted writes
   void clone_d();
   uint8_t* data_clone_d() const { return (uint8_t*)m_puClone_d + sizeof(reference); }
   unsigned m_uAllocated_d;///< size allocated in debug
   uint8_t* m_puClone_d = nullptr; ///< copy of working buffer to check for overwrites

   bool compare_d() const { return ( memcmp( m_puClone_d, this, m_uAllocated_d ) == 0 ); }
   void delete_d() { assert( m_puClone_d != nullptr ); 
      delete [] m_puClone_d; m_puClone_d = nullptr; }
#endif // DEBUG_RELEASE


   // static void delete_reference_s( void* p ) { delete [] (uint8_t*)p; }
};




/**
 * \brief container for reference items storing blob data
 *
 * Blob items managed by references should not be deleted until where the data is
 * used is deleted. It is not coded to be able to remove and insert values into
 * references object.
 * 
 * @code
// add three values into and find one of those
gd::table::references referencesTest;
referencesTest.add( "123" );
referencesTest.add( "456" );
referencesTest.add( "789" );
auto iIndex = referencesTest.find( "456" );
 * @endcode
 * 
 * @code
// table using references internally to store blob information,
// here you do not need to set max column size
gd::table::table_column_buffer tableTest( 100 );                               // pre allocate 100 rows
tableTest.column_add( { { "rstring", 0}, { "rstring", 0}, { "rstring", 0} }, gd::table::tag_type_name{} ); // add columns
tableTest.prepare();                                                           // prepare table

tableTest.row_add();                                                           // add row to table
tableTest.cell_set( 0, 0, "123" );
tableTest.cell_set( 0, 1, "456" );
tableTest.cell_set( 0, 2, "789" );
tableTest.row_add();                                                           // and another row
tableTest.cell_set( 1, 0, "123" );
tableTest.cell_set( 1, 1, "456" );
tableTest.cell_set( 1, 2, "789" );

// add get value from row 1 and cell 0
{
   auto v_ = tableTest.cell_get_variant_view( 1, 0 );
   auto s_ = v_.as_string();
}

// copy table add get value from row 1 and cell 0
{
   gd::table::table_column_buffer tableTest2( tableTest );
   auto v_ = tableTest2.cell_get_variant_view( 1, 0 );
   auto s_ = v_.as_string();
}
 * @endcode
 */
struct references
{
   // ## iterator support ---------------------------------------------------------

   /// iterator class for references container
   struct iterator
   {
      // ## iterator traits

      using iterator_category = std::random_access_iterator_tag;
      using value_type = reference*;
      using difference_type = std::ptrdiff_t;
      using pointer = reference**;
      using reference_type = reference*&;

      iterator() : m_pCurrent(nullptr) {}
      explicit iterator(std::unique_ptr<uint8_t[]>* pCurrent) : m_pCurrent(pCurrent) {}

      reference* operator*() const { return (reference*)m_pCurrent->get(); }
      reference* operator->() const { return (reference*)m_pCurrent->get(); }

      iterator& operator++() { ++m_pCurrent; return *this; }
      iterator operator++(int) { iterator tmp = *this; ++m_pCurrent; return tmp; }
      iterator& operator--() { --m_pCurrent; return *this; }
      iterator operator--(int) { iterator tmp = *this; --m_pCurrent; return tmp; }

      iterator& operator+=(difference_type n) { m_pCurrent += n; return *this; }
      iterator& operator-=(difference_type n) { m_pCurrent -= n; return *this; }
      iterator operator+(difference_type n) const { return iterator(m_pCurrent + n); }
      iterator operator-(difference_type n) const { return iterator(m_pCurrent - n); }
      difference_type operator-(const iterator& o) const { return m_pCurrent - o.m_pCurrent; }

      reference* operator[](difference_type n) const { return (reference*)(m_pCurrent[n].get()); }

      bool operator==(const iterator& o) const { return m_pCurrent == o.m_pCurrent; }
      bool operator!=(const iterator& o) const { return m_pCurrent != o.m_pCurrent; }
      bool operator<(const iterator& o) const { return m_pCurrent < o.m_pCurrent; }
      bool operator<=(const iterator& o) const { return m_pCurrent <= o.m_pCurrent; }                 
      bool operator>(const iterator& o) const { return m_pCurrent > o.m_pCurrent; }
      bool operator>=(const iterator& o) const { return m_pCurrent >= o.m_pCurrent; }

      std::unique_ptr<uint8_t[]>* m_pCurrent;
   };

   /// const iterator class for references container
   struct const_iterator
   {
      using iterator_category = std::random_access_iterator_tag;
      using value_type = const reference*;
      using difference_type = std::ptrdiff_t;
      using pointer = const reference**;
      using reference_type = const reference*&;

      const_iterator() : m_pCurrent(nullptr) {}
      explicit const_iterator(const std::unique_ptr<uint8_t[]>* pCurrent) : m_pCurrent(pCurrent) {}
      const_iterator(const iterator& it) : m_pCurrent(&(*it.m_pCurrent)) {}

      const reference* operator*() const { return (const reference*)m_pCurrent->get(); }
      const reference* operator->() const { return (const reference*)m_pCurrent->get(); }

      const_iterator& operator++() { ++m_pCurrent; return *this; }
      const_iterator operator++(int) { const_iterator tmp = *this; ++m_pCurrent; return tmp; }
      const_iterator& operator--() { --m_pCurrent; return *this; }
      const_iterator operator--(int) { const_iterator tmp = *this; --m_pCurrent; return tmp; }

      const_iterator& operator+=(difference_type n) { m_pCurrent += n; return *this; }
      const_iterator& operator-=(difference_type n) { m_pCurrent -= n; return *this; }
      const_iterator operator+(difference_type n) const { return const_iterator(m_pCurrent + n); }
      const_iterator operator-(difference_type n) const { return const_iterator(m_pCurrent - n); }
      difference_type operator-(const const_iterator& o) const { return m_pCurrent - o.m_pCurrent; }

      const reference* operator[](difference_type n) const { return (const reference*)(m_pCurrent[n].get()); }

      bool operator==(const const_iterator& o) const { return m_pCurrent == o.m_pCurrent; }
      bool operator!=(const const_iterator& o) const { return m_pCurrent != o.m_pCurrent; }
      bool operator<(const const_iterator& o) const { return m_pCurrent < o.m_pCurrent; }
      bool operator<=(const const_iterator& o) const { return m_pCurrent <= o.m_pCurrent; }
      bool operator>(const const_iterator& o) const { return m_pCurrent > o.m_pCurrent; }
      bool operator>=(const const_iterator& o) const { return m_pCurrent >= o.m_pCurrent; }

      const std::unique_ptr<uint8_t[]>* m_pCurrent;
   };

   using reverse_iterator = std::reverse_iterator<iterator>;
   using const_reverse_iterator = std::reverse_iterator<const_iterator>;

   // ## construction -------------------------------------------------------------

   references() {}
   references( const references& o );
   references( references&& o ) noexcept {
      m_vectorReference = std::move( o.m_vectorReference );
   }
   references& operator=( const references& o );
   references& operator=( references&& o ) noexcept {
      m_vectorReference = std::move( o.m_vectorReference );
      return *this;
   }
   ~references() {
#if DEBUG_RELEASE > 0
      for( auto& it : m_vectorReference ) { ((reference*)it.get())->delete_d(); }
#endif
   }

   /// adds value to references internal list of values
   uint64_t add( const gd::variant_view& v_ );
   std::byte* add( uint64_t uSize, tag_buffer );
   /// set blob value to value with specified index
   void set( uint64_t uIndex, const uint8_t* puData, unsigned uSize );

   /// Return pointer to reference item in internal list
   reference* at( std::size_t uIndex ) const noexcept { return (reference*)m_vectorReference[uIndex].get(); }
   /// Find index for value if it exist in internal list
   int64_t find( const gd::variant_view& variantviewFindValue ) const noexcept;
   /// Add to reference counter for specific value at index
   void add_reference( std::size_t uIndex ) { assert( uIndex < m_vectorReference.size() ); at(uIndex)->add_reference(); }
   /// Get number of reference items in internal list
   std::size_t size() const noexcept { return m_vectorReference.size(); }
   /// Returns whether the references is empty (i.e. no references added).
   bool empty() const noexcept { return m_vectorReference.empty(); }

   /// Allocate memory for reference object and return pointer to reference item
   reference* allocate( const reference& r_ );
   reference* allocate( const uint8_t* puData ) { return allocate( *(reference*)puData ); }

   /// Clear all references and free memory
   void clear() noexcept { m_vectorReference.clear(); }

   // ## iterator methods ---------------------------------------------------------

   iterator begin() noexcept { return iterator(m_vectorReference.data()); }
   const_iterator begin() const noexcept { return const_iterator(m_vectorReference.data()); }
   const_iterator cbegin() const noexcept { return const_iterator(m_vectorReference.data()); }
   iterator end() noexcept { return iterator(m_vectorReference.data() + m_vectorReference.size()); }
   const_iterator end() const noexcept { return const_iterator(m_vectorReference.data() + m_vectorReference.size()); }
   const_iterator cend() const noexcept { return const_iterator(m_vectorReference.data() + m_vectorReference.size()); }
#if GD_COMPILER_HAS_CPP20_SUPPORT
   reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
   const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }
   const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator(cend()); }
   reverse_iterator rend() noexcept { return reverse_iterator(begin()); }
   const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }
   const_reverse_iterator crend() const noexcept { return const_reverse_iterator(cbegin()); }
#endif // GD_COMPILER_HAS_CPP20_SUPPORT

   // ## attributes
   std::vector< std::unique_ptr<uint8_t[]> > m_vectorReference;

   static void copy_data_s( reference* preference, const uint8_t* puData, unsigned uSize );
};

// ## helper object used to pass table information as arguments
namespace argument
{

   /**
    * \brief column is a data transfer object that can be used to create or work on table columns
    *
    * `column` hold information
    */
   struct column
   {
   // ## construction ------------------------------------------------------------
      column() {}
      // copy
      column(const column& o) { common_construct(o); }
      // assign
      column& operator=(const column& o) { common_construct(o); return *this; }

      ~column() {}
      // common copy
      void common_construct(const column& o) { m_uType = o.m_uType; m_uSize = o.m_uSize; m_stringName = o.m_stringName; m_stringAlias = o.m_stringAlias; }

   // ## methods -----------------------------------------------------------------
      unsigned type() const { return m_uType; }
      void type( unsigned uType ) { m_uType = uType; }
      unsigned size() const { return m_uSize; }
      void size( unsigned uSize ) { m_uSize = uSize; }
      std::string_view name() const { return m_stringName; }
      void name( const std::string_view& stringName ) { m_stringName = stringName; }
      std::string_view alias() const { return m_stringAlias; }
      void alias( const std::string_view& stringAlias ) { m_stringAlias = stringAlias; }

      void clear() noexcept { m_uSize = 0; m_stringName = std::string_view{}; m_stringAlias = std::string_view{}; }


   // ## attributes --------------------------------------------------------------
      unsigned m_uType = 0;
      unsigned m_uSize = 0;
      std::string_view m_stringName;
      std::string_view m_stringAlias;
   };

}

/// read argument column from vector with strings
std::pair<bool, std::string> assign_to_column_g( argument::column& c_, const std::vector<std::string_view>& vectorColumnData );


_GD_TABLE_END

#if defined(__clang__)
   #pragma clang diagnostic pop
#elif defined(__GNUC__)
   #pragma GCC diagnostic pop
#elif defined(_MSC_VER)
   #pragma warning(pop)
#endif
