// @FILE [tag: table, storage, file] [description: Static table stored on disk with a configurable window of cached rows] [type: source] [name: gd_table_storage.cpp]

#include <algorithm>
#include <cstring>
#include <limits>

#include "gd_table_storage.h"

_GD_TABLE_STORAGE_BEGIN

// ## helpers used to write and read the file format --------------------------

namespace {
   /// Closes the stream when the scope ends, unless it should be kept open
   struct file_close_guard
   {
      file_close_guard(std::ifstream& ifstreamFile, bool bKeepOpen) : m_pifstreamFile(&ifstreamFile), m_bKeep(bKeepOpen) {}
      ~file_close_guard() { if(m_bKeep == false) m_pifstreamFile->close(); }
      std::ifstream* m_pifstreamFile;
      bool m_bKeep = false;
   }; 
}

/** ---------------------------------------------------------------------------
 * @brief Write a value as raw bytes to stream
 * @param ostreamFile stream value is written to
 * @param value value that is written
*/
template<typename TYPE>
void table::write_value_s( std::ostream& ostreamFile, const TYPE& value )
{
   ostreamFile.write( reinterpret_cast<const char*>( &value ), (std::streamsize)sizeof( TYPE ) );
}

/** ---------------------------------------------------------------------------
 * @brief Read a value as raw bytes from stream
 * @param istreamFile stream value is read from
 * @param value reference to value that is read
 * @return true if all bytes for value was read, false if stream ended
*/
template<typename TYPE>
bool table::read_value_s( std::istream& istreamFile, TYPE& value )
{
   istreamFile.read( reinterpret_cast<char*>( &value ), (std::streamsize)sizeof( TYPE ) );
   return istreamFile.gcount() == (std::streamsize)sizeof( TYPE );
}

/** ---------------------------------------------------------------------------
 * @brief Read a value as raw bytes from a buffer and move position past the value
 * @param vectorBuffer buffer with bytes
 * @param uPosition position in buffer where to read value, moved to next value if ok
 * @param value reference to value that is read
 * @return true if value was read, false if there are not enough bytes in buffer
*/
template<typename TYPE>
bool table::read_buffer_value_s( const std::vector<uint8_t>& vectorBuffer, std::size_t& uPosition, TYPE& value )
{
   if( uPosition > vectorBuffer.size() || sizeof( TYPE ) > vectorBuffer.size() - uPosition ) return false;
   std::memcpy( &value, vectorBuffer.data() + uPosition, sizeof( TYPE ) );
   uPosition += sizeof( TYPE );
   return true;
}

/** ---------------------------------------------------------------------------
 * @brief Read text with known size from stream
 * @param istreamFile stream text is read from
 * @param uSize number of bytes to read
 * @param stringValue string that gets the text
 * @return true if all bytes was read
*/
bool table::read_string_s( std::istream& istreamFile, uint64_t uSize, std::string& stringValue )
{
   if( uSize > (uint64_t)(std::numeric_limits<std::size_t>::max)() ) return false;
   stringValue.resize( (std::size_t)uSize );
   if( uSize == 0 ) return true;
   istreamFile.read( stringValue.data(), (std::streamsize)uSize );
   return istreamFile.gcount() == (std::streamsize)uSize;
}

/** ---------------------------------------------------------------------------
 * @brief Copy value to a stored value that owns the bytes
 * @param variantviewValue value to store
 * @param valueStored stored value that gets type, length and bytes
 * @return true if value can be stored, false for pointers and types that can't be stored on disk
*/
bool table::store_value_s( const gd::variant_view& variantviewValue, stored_value& valueStored )
{
   valueStored.m_uType = variantviewValue.type();
   valueStored.m_uLength = variantviewValue.length();
   valueStored.m_vectorData.clear();
   unsigned uTypeNumber = variantviewValue.type_number();
   if( uTypeNumber == gd::variant_type::eTypeNumberUnknown ) return true;        // null value, nothing to store
   if( uTypeNumber == gd::variant_type::eTypeNumberPointer ) return false;       // pointers has no meaning on disk

   std::size_t uByteSize = 0;
   if( variantviewValue.is_primitive() == true )
   {
      uByteSize = gd::types::value_size_g( uTypeNumber );
   }
   else if( uTypeNumber == gd::variant_type::eTypeNumberGuid )
   {
      uByteSize = 16;
   }
   else
   {
      switch( uTypeNumber )
      {
      case gd::variant_type::eTypeNumberString:
      case gd::variant_type::eTypeNumberUtf8String:
      case gd::variant_type::eTypeNumberWString:
      case gd::variant_type::eTypeNumberUtf32String:
      case gd::variant_type::eTypeNumberBinary:
         uByteSize = variantviewValue.length_in_bytes();
         break;
      default:
         return false;
      }
   }

   const uint8_t* puValue = variantviewValue.data();
   if( uByteSize != 0 && puValue == nullptr ) return false;
   if( uByteSize != 0 ) valueStored.m_vectorData.assign( puValue, puValue + uByteSize );
   return true;
}

/** ---------------------------------------------------------------------------
 * @brief Create a view for a stored value, the view points to bytes owned by the stored value
 * @param valueStored value that the view is created for
 * @return gd::variant_view view for value, null if stored value is null
*/
gd::variant_view table::to_variant_view_s( const stored_value& valueStored )
{
   if( valueStored.m_uType == gd::variant_type::eTypeUnknown ) return {};
   unsigned uTypeNumber = valueStored.m_uType & 0xff;
   if( gd::types::is_primitive_g( uTypeNumber ) == true )
   {
      uint64_t uValue = 0;
                                                                                                   assert( valueStored.m_vectorData.size() <= sizeof( uValue ) );
      if( valueStored.m_vectorData.empty() == false ) std::memcpy( &uValue, valueStored.m_vectorData.data(), valueStored.m_vectorData.size() );
      return gd::variant_view( valueStored.m_uType, uValue, 0 );
   }
   return gd::variant_view( valueStored.m_uType, const_cast<uint8_t*>( valueStored.m_vectorData.data() ), valueStored.m_uLength );
}

/** ---------------------------------------------------------------------------
 * @brief Calculate how many bytes all values in row needs in the file
 * @param rowValue row that size is calculated for
 * @return uint64_t number of bytes for payload (row header is not included)
*/
uint64_t table::calculate_payload_size_s( const row_data& rowValue )
{
   uint64_t uPayloadSize = 0;
   for( const auto& valueStored : rowValue.m_vectorValue ) { uPayloadSize += calculate_value_size_s( valueStored, {} ); }
   for( const auto& valueExtra : rowValue.m_vectorExtraValue ) { uPayloadSize += calculate_value_size_s( valueExtra.m_value, valueExtra.m_stringName ); }
   return uPayloadSize;
}

/** ---------------------------------------------------------------------------
 * @brief Write one value to file, value is stored as: name size, type, length, data size, name, data
 * @param ostreamFile stream value is written to
 * @param stringName name for value, empty for values that belong to a column
 * @param valueStored value to write
*/
void table::write_stored_value_s( std::ostream& ostreamFile, const std::string_view& stringName, const stored_value& valueStored )
{
   write_value_s( ostreamFile, (uint32_t)stringName.size() );
   write_value_s( ostreamFile, valueStored.m_uType );
   write_value_s( ostreamFile, valueStored.m_uLength );
   write_value_s( ostreamFile, (uint64_t)valueStored.m_vectorData.size() );
   if( stringName.empty() == false ) ostreamFile.write( stringName.data(), (std::streamsize)stringName.size() );
   if( valueStored.m_vectorData.empty() == false ) ostreamFile.write( reinterpret_cast<const char*>( valueStored.m_vectorData.data() ), (std::streamsize)valueStored.m_vectorData.size() );
}

/** ---------------------------------------------------------------------------
 * @brief Read one value from a row payload, sizes are validated before any bytes are copied
 * @param vectorBuffer payload for row
 * @param uPosition position in payload where value starts, moved to next value if ok
 * @param stringName name for value, empty for values that belong to a column
 * @param valueStored value that is read
 * @return true if value was read, false if payload is corrupt
*/
bool table::read_stored_value_s( const std::vector<uint8_t>& vectorBuffer, std::size_t& uPosition, std::string& stringName, stored_value& valueStored )
{
   uint32_t uNameSize = 0;
   uint64_t uDataSize = 0;
   if( read_buffer_value_s( vectorBuffer, uPosition, uNameSize ) == false ) return false;
   if( read_buffer_value_s( vectorBuffer, uPosition, valueStored.m_uType ) == false ) return false;
   if( read_buffer_value_s( vectorBuffer, uPosition, valueStored.m_uLength ) == false ) return false;
   if( read_buffer_value_s( vectorBuffer, uPosition, uDataSize ) == false ) return false;
   if( uNameSize > eMaximumNameSize || uNameSize > vectorBuffer.size() - uPosition ) return false;
   if( uDataSize > eMaximumRecordSize || uDataSize > vectorBuffer.size() - uPosition - uNameSize ) return false;

   stringName.assign( reinterpret_cast<const char*>( vectorBuffer.data() + uPosition ), uNameSize );
   uPosition += uNameSize;
   valueStored.m_vectorData.resize( (std::size_t)uDataSize );
   if( uDataSize != 0 )
   {
      std::memcpy( valueStored.m_vectorData.data(), vectorBuffer.data() + uPosition, (std::size_t)uDataSize );
      uPosition += (std::size_t)uDataSize;
   }
   return true;
}

// ## storage -------------------------------------------------------------------

/** ---------------------------------------------------------------------------
 * @brief Start a new table, the file is written when commit is called
 * @code
gd::table::storage::table tableStorage;
auto pairCreate = tableStorage.create( "items.gdt", 32 );
if( pairCreate.first == false ) { std::cout << pairCreate.second; }
 * @endcode
 * @param stringPath path to file that is created
 * @param uWindowRows max number of rows kept in memory when table is read, minimum is one row
 * @return std::pair<bool, std::string> true and empty string if ok, false and error text if failed
*/
std::pair<bool, std::string> table::create( std::string_view stringPath, std::size_t uWindowRows )
{                                                                                                  assert(stringPath.empty() == false );
   clear();
   m_stringPath.assign( stringPath.data(), stringPath.size() );
   m_uWindowRows = std::max<std::size_t>( 1, uWindowRows );
   set_writeable(true);
   return { true, {} };
}

/** ---------------------------------------------------------------------------
 * @brief Open an existing table file and validate it
 *
 * The complete chain of row records is checked once, row offsets and identifiers are kept in memory.
 * After that any row can be reached directly. Row values are read from disk when needed.
 *
 * @code
gd::table::storage::table tableStorage;
auto pairOpen = tableStorage.open( "items.gdt", 16 );
if( pairOpen.first == true ) { auto uCount = tableStorage.get_row_count(); }
 * @endcode
 * @param stringPath path to existing file
 * @param uWindowRows max number of rows kept in memory, minimum is one row
 * @return std::pair<bool, std::string> true and empty string if ok, false and error text if the file isn't a valid table
*/
std::pair<bool, std::string> table::open( std::string_view stringPath, std::size_t uWindowRows )
{                                                                                                  assert(stringPath.empty() == false );
   clear();
   m_stringPath.assign( stringPath.data(), stringPath.size() );
   m_uWindowRows = std::max<std::size_t>( 1, uWindowRows );

   if(m_ifstreamFile.is_open() == false)
   {
      m_ifstreamFile.open(m_stringPath, std::ios::binary);
      if(m_ifstreamFile.is_open() == false) return set_error( "Unable to open table storage file: " + m_stringPath );
   }
   std::ifstream& ifstreamFile = m_ifstreamFile;
   file_close_guard guard_(ifstreamFile, false);

   ifstreamFile.seekg( 0, std::ios::end );
   std::streamoff iFileSize = ifstreamFile.tellg();
   ifstreamFile.seekg( 0, std::ios::beg );
   if( iFileSize < 0 ) return set_error( "Unable to determine table storage file size" );

   // ## read file header

   uint64_t uMagic = 0;
   uint32_t uVersion = 0;
   uint32_t uColumnCount = 0;
   uint64_t uRowCount = 0;
   uint64_t uFirstRowOffset = 0;
   if( read_value_s( ifstreamFile, uMagic ) == false || read_value_s( ifstreamFile, uVersion ) == false ||
       read_value_s( ifstreamFile, uColumnCount ) == false || read_value_s( ifstreamFile, uRowCount ) == false ||
       read_value_s( ifstreamFile, uFirstRowOffset ) == false ) { return set_error( "Table storage header is incomplete" ); }
   if( uMagic != file_magic_s() || uVersion != eFileVersion ) return set_error( "Table storage file has an unsupported format" );
   if( uFirstRowOffset > (uint64_t)iFileSize ) return set_error( "Table storage first row offset is outside the file" );

   // ## read column information

   for( uint32_t uColumn = 0; uColumn < uColumnCount; uColumn++ )
   {
      uint32_t uState = 0, uType = 0, uCType = 0, uSize = 0, uPrimitiveSize = 0, uPosition = 0, uNameSize = 0, uAliasSize = 0;
      std::string stringName;
      std::string stringAlias;

      if( read_value_s( ifstreamFile, uState ) == false || read_value_s( ifstreamFile, uType ) == false ||
          read_value_s( ifstreamFile, uCType ) == false || read_value_s( ifstreamFile, uSize ) == false ||
          read_value_s( ifstreamFile, uPrimitiveSize ) == false || read_value_s( ifstreamFile, uPosition ) == false ||
          read_value_s( ifstreamFile, uNameSize ) == false || read_value_s( ifstreamFile, uAliasSize ) == false ) { return set_error( "Table storage column metadata is incomplete" ); }
      if( uNameSize > eMaximumNameSize || uAliasSize > eMaximumNameSize ) return set_error( "Table storage column name is too large" );
      if( read_string_s( ifstreamFile, uNameSize, stringName ) == false || read_string_s( ifstreamFile, uAliasSize, stringAlias ) == false ) { return set_error( "Table storage column name data is incomplete" ); }

      detail::column columnValue;
      columnValue.state( uState );
      columnValue.type( uType );
      columnValue.ctype( uCType );
      columnValue.size( uSize );
      columnValue.primitive_size( uPrimitiveSize );
      columnValue.position( uPosition );
      columnValue.name( stringName );
      columnValue.alias( stringAlias );
      m_columns.add( columnValue );
   }

   if( (uint64_t)ifstreamFile.tellg() != uFirstRowOffset ) return set_error( "Table storage first row offset is inconsistent" );

   // ## walk all row records, each record points back to the size of the previous record

   m_vectorRowOffset.reserve( (std::size_t)std::min<uint64_t>( uRowCount, (std::numeric_limits<std::size_t>::max)() ) );
   m_vectorRowIdentifier.reserve( m_vectorRowOffset.capacity() );
   uint64_t uPreviousRecordSize = 0;
   for( uint64_t uRow = 0; uRow < uRowCount; uRow++ )
   {
      uint64_t uRowOffset = (uint64_t)ifstreamFile.tellg();
      uint32_t uRowMagic = 0;
      uint64_t uIdentifier = 0;
      uint64_t uStoredPreviousSize = 0;
      uint64_t uPayloadSize = 0;
      uint32_t uBaseValueCount = 0;
      uint32_t uExtraValueCount = 0;
      if( read_value_s( ifstreamFile, uRowMagic ) == false || read_value_s( ifstreamFile, uIdentifier ) == false ||
          read_value_s( ifstreamFile, uStoredPreviousSize ) == false || read_value_s( ifstreamFile, uPayloadSize ) == false ||
          read_value_s( ifstreamFile, uBaseValueCount ) == false || read_value_s( ifstreamFile, uExtraValueCount ) == false ) { return set_error( "Table storage row header is incomplete" ); }

      uint64_t uRecordSize = row_header_size_s() + uPayloadSize;
      if( uRowMagic != row_magic_s() || uBaseValueCount != m_columns.size() || uStoredPreviousSize != uPreviousRecordSize ||
          uPayloadSize > eMaximumRecordSize || uRecordSize > (uint64_t)iFileSize - uRowOffset ) { return set_error( "Table storage row record is invalid" ); }

      m_vectorRowOffset.push_back( uRowOffset );
      m_vectorRowIdentifier.push_back( uIdentifier );
      ifstreamFile.seekg( (std::streamoff)uPayloadSize, std::ios::cur );
      uPreviousRecordSize = uRecordSize;
   }

   if( ifstreamFile.tellg() != iFileSize ) return set_error( "Table storage file has trailing or missing row data" );

   set_prepared(true);
   set_open(true);
   set_writeable(false);

   guard_.m_bKeep = is_keep_open(); // keep file open if requested

   return { true, {} };
}

/** ---------------------------------------------------------------------------
 * @brief Lock columns, after this rows can be added
 * @code
tableStorage.column_add( "uint64", 0, "id" );
tableStorage.prepare();
 * @endcode
 * @return std::pair<bool, std::string> true and empty string if ok, false and error text if table isn't created
*/
std::pair<bool, std::string> table::prepare()
{
   if( is_writeable() == false ) return set_error( "Table storage is not in write mode" );
   if( is_prepared() == true ) return set_error( "Table storage is already prepared" );
   if( m_stringPath.empty() == true ) return set_error( "Table storage path is empty" );
   set_prepared(true);
   return { true, {} };
}

/** ---------------------------------------------------------------------------
 * @brief Write columns and rows to file and reopen the file as a read only table
 *
 * All rows are validated before the file is created. Rows that are staged for writing are
 * released when the file is opened, after commit rows are read from disk and kept in the window.
 *
 * @return std::pair<bool, std::string> true and empty string if ok, false and error text if the file couldn't be written
*/
std::pair<bool, std::string> table::commit()
{
   if( is_writeable() == false ) return set_error( "Table storage is read-only" );
   if( is_prepared() == false ) return set_error( "Table storage has not been prepared" );
   if( is_error() == true ) return { false, m_stringError };

   std::string stringPath = m_stringPath;                // open clears the table so keep path and window for reopen
   std::size_t uWindowRows = m_uWindowRows;

   // ## calculate sizes before anything is written

   std::vector<uint64_t> vectorPayloadSize;
   vectorPayloadSize.reserve( m_vectorRow.size() );
   uint64_t uFirstRowOffset = file_header_size_s();
   for( const auto& columnValue : m_columns ) { uFirstRowOffset += column_header_size_s() + columnValue.name().size() + columnValue.alias().size(); }
   for( const auto& rowValue : m_vectorRow )
   {
      uint64_t uPayloadSize = calculate_payload_size_s( rowValue );
      if( uPayloadSize > eMaximumRecordSize ) return set_error( "Table storage row payload exceeds the supported size" );
      vectorPayloadSize.push_back( uPayloadSize );
   }

   std::ofstream ofstreamFile( stringPath, std::ios::binary | std::ios::trunc );
   if( ofstreamFile.is_open() == false ) return set_error( "Unable to create table storage file: " + stringPath );

   // ## file header and columns

   write_value_s( ofstreamFile, file_magic_s() );
   write_value_s( ofstreamFile, (uint32_t)eFileVersion );
   write_value_s( ofstreamFile, (uint32_t)m_columns.size() );
   write_value_s( ofstreamFile, (uint64_t)m_vectorRow.size() );
   write_value_s( ofstreamFile, uFirstRowOffset );
   for( const auto& columnValue : m_columns )
   {
      std::string_view stringName = columnValue.name();
      std::string_view stringAlias = columnValue.alias();
      write_value_s( ofstreamFile, (uint32_t)columnValue.state() );
      write_value_s( ofstreamFile, (uint32_t)columnValue.type() );
      write_value_s( ofstreamFile, (uint32_t)columnValue.ctype() );
      write_value_s( ofstreamFile, (uint32_t)columnValue.size() );
      write_value_s( ofstreamFile, (uint32_t)columnValue.primitive_size() );
      write_value_s( ofstreamFile, (uint32_t)columnValue.position() );
      write_value_s( ofstreamFile, (uint32_t)stringName.size() );
      write_value_s( ofstreamFile, (uint32_t)stringAlias.size() );
      ofstreamFile.write( stringName.data(), (std::streamsize)stringName.size() );
      ofstreamFile.write( stringAlias.data(), (std::streamsize)stringAlias.size() );
   }

   // ## row records

   uint64_t uPreviousRecordSize = 0;
   for( std::size_t uRow = 0; uRow < m_vectorRow.size(); uRow++ )
   {
      const row_data& rowValue = m_vectorRow[uRow];
      uint64_t uPayloadSize = vectorPayloadSize[uRow];
      write_value_s( ofstreamFile, row_magic_s() );
      write_value_s( ofstreamFile, rowValue.m_uIdentifier );
      write_value_s( ofstreamFile, uPreviousRecordSize );
      write_value_s( ofstreamFile, uPayloadSize );
      write_value_s( ofstreamFile, (uint32_t)rowValue.m_vectorValue.size() );
      write_value_s( ofstreamFile, (uint32_t)rowValue.m_vectorExtraValue.size() );
      for( const auto& valueStored : rowValue.m_vectorValue ) { write_stored_value_s( ofstreamFile, std::string_view{}, valueStored ); }
      for( const auto& valueExtra : rowValue.m_vectorExtraValue ) { write_stored_value_s( ofstreamFile, valueExtra.m_stringName, valueExtra.m_value ); }
      uPreviousRecordSize = row_header_size_s() + uPayloadSize;
   }

   bool bGood = ofstreamFile.good();
   ofstreamFile.close();
   if( bGood == false ) return set_error( "Unable to finish writing table storage file" );

   return open( stringPath, uWindowRows );
}

/** ---------------------------------------------------------------------------
 * @brief Remove columns, rows and the row window, table is ready to be used again with create or open
*/
void table::clear()
{
   m_columns.clear();
   m_vectorRow.clear();
   m_vectorRowOffset.clear();
   m_vectorRowIdentifier.clear();
   m_listRowCache.clear();
   m_stringPath.clear();
   m_stringError.clear();
   m_uFlags &= eFlagKeepOpen; // clear flags, `writeable`, `prepared`, `open` and `error` are cleared
   m_ifstreamFile.close();

}

/** ---------------------------------------------------------------------------
 * @brief Change how many rows are kept in memory, rows that no longer fit are removed from the window
 * @param uWindowRows new max number of rows, zero selects one row
*/
void table::set_window_rows( std::size_t uWindowRows )
{
   m_uWindowRows = std::max<std::size_t>( 1, uWindowRows );
   while( m_listRowCache.size() > m_uWindowRows ) m_listRowCache.pop_back();
}

// ## column --------------------------------------------------------------------

/** ---------------------------------------------------------------------------
 * @brief Add multiple columns where type is given as name
 * @code
tableStorage.column_add( { { "uint64", 0, "id" }, { "rstring", 100, "name" } }, gd::table::tag_type_name{} );
 * @endcode
 * @param vectorColumn columns to add
 * @param {string_view} vectorColumn[][0] column type name
 * @param {unsigned} vectorColumn[][1] column max size if needed
 * @param {string_view} vectorColumn[][2] column name
 * @return table& reference to table
*/
table& table::column_add( const std::vector<std::tuple<std::string_view, unsigned, std::string_view>>& vectorColumn, tag_type_name )
{                                                                                                  assert( is_writeable() == true ); assert( is_prepared() == false );
   for( const auto& it : vectorColumn ) { column_add( std::get<0>( it ), std::get<1>( it ), std::get<2>( it ) ); }
   return *this;
}

/** ---------------------------------------------------------------------------
 * @brief Find index to column for column name
 * @param stringName column name
 * @return unsigned index to column, (unsigned)-1 if column is not found
*/
unsigned table::column_get_index( const std::string_view& stringName ) const noexcept
{
   for( unsigned uColumn = 0; uColumn < get_column_count(); uColumn++ )
   {
      if( m_columns.name( uColumn ) == stringName ) return uColumn;
   }
   return (unsigned)-1;
}

/** ---------------------------------------------------------------------------
 * @brief Find index to column for column alias
 * @param stringAlias column alias
 * @return unsigned index to column, (unsigned)-1 if column is not found
*/
unsigned table::column_get_index( const std::string_view& stringAlias, tag_alias ) const noexcept
{
   for( unsigned uColumn = 0; uColumn < get_column_count(); uColumn++ )
   {
      if( m_columns.alias( uColumn ) == stringAlias ) return uColumn;
   }
   return (unsigned)-1;
}

// ## row -----------------------------------------------------------------------

/** ---------------------------------------------------------------------------
 * @brief Add an empty row, all columns are null until values are set
 * @return uint64_t index to the new row
*/
uint64_t table::row_add_one()
{                                                                                                  assert( is_writeable() == true ); assert( is_prepared() == true );
   row_data rowValue;
   rowValue.m_uIdentifier = (uint64_t)m_vectorRow.size();   // identifier defaults to row index
   rowValue.m_vectorValue.resize( get_column_count() );
   m_vectorRow.push_back( std::move( rowValue ) );
   return (uint64_t)m_vectorRow.size() - 1;
}

/** ---------------------------------------------------------------------------
 * @brief Set values for row, values are matched with columns in the order columns were added
 * @param uRow index to row that gets values
 * @param vectorValue values for row, extra values are ignored if there are more values than columns
*/
void table::row_set( uint64_t uRow, const std::vector<gd::variant_view>& vectorValue )
{                                                                                                  assert( is_writeable() == true ); assert( uRow < m_vectorRow.size() );
   unsigned uCount = (unsigned)std::min<std::size_t>( vectorValue.size(), get_column_count() );
   for( unsigned uColumn = 0; uColumn < uCount; uColumn++ ) { cell_set( uRow, uColumn, vectorValue[uColumn] ); }
}

/** ---------------------------------------------------------------------------
 * @brief Set values for row and convert each value to the type for the column
 * @param uRow index to row that gets values
 * @param vectorValue values for row
*/
void table::row_set( uint64_t uRow, const std::vector<gd::variant_view>& vectorValue, tag_convert )
{                                                                                                  assert( is_writeable() == true ); assert( uRow < m_vectorRow.size() );
   unsigned uCount = (unsigned)std::min<std::size_t>( vectorValue.size(), get_column_count() );
   for( unsigned uColumn = 0; uColumn < uCount; uColumn++ ) { cell_set( uRow, uColumn, vectorValue[uColumn], tag_convert{} ); }
}

/** ---------------------------------------------------------------------------
 * @brief Set values for row where each value is selected by name
 * @code
tableStorage.row_set( uRow, { { "id", 1ULL }, { "comment", "only in this row" } } );
 * @endcode
 * @param uRow index to row that gets values
 * @param vectorValue name and value, names that are not columns are stored as extra values in the row
*/
void table::row_set( uint64_t uRow, const std::vector<std::pair<std::string_view, gd::variant_view>>& vectorValue )
{                                                                                                  assert( is_writeable() == true ); assert( uRow < m_vectorRow.size() );
   for( const auto& pairValue : vectorValue ) { cell_set( uRow, pairValue.first, pairValue.second ); }
}

/** ---------------------------------------------------------------------------
 * @brief Get all cells for row, cells are used to read and write values
 * @param uRow index to row
 * @return row_value_type vector with one cell for each column
*/
table::row_value_type table::row_get( uint64_t uRow, tag_cell )
{                                                                                                  assert( uRow < get_row_count() );
   row_value_type vectorCell;
   vectorCell.reserve( get_column_count() );
   for( unsigned uColumn = 0; uColumn < get_column_count(); uColumn++ ) { vectorCell.emplace_back( this, uRow, uColumn ); }
   return vectorCell;
}

table::row_const_value_type table::row_get( uint64_t uRow, tag_cell ) const
{                                                                                                  assert( uRow < get_row_count() );
   row_value_type vectorCell;
   vectorCell.reserve( get_column_count() );
   for( unsigned uColumn = 0; uColumn < get_column_count(); uColumn++ ) { vectorCell.emplace_back( const_cast<table*>( this ), uRow, uColumn ); }
   return vectorCell;
}

// ## cell ----------------------------------------------------------------------

/** ---------------------------------------------------------------------------
 * @brief Get cell value, the row is read from disk if it isn't in the window
 * @param uRow index to row
 * @param uColumn index to column, index after the last column is used to reach row local extra values
 * @return gd::variant_view view for value, null view if there is no value
*/
gd::variant_view table::cell_get_variant_view( uint64_t uRow, unsigned uColumn ) const
{                                                                                                  assert( uRow < get_row_count() );
   const row_data* prowData = get_row_data( uRow );
   if( uColumn < prowData->m_vectorValue.size() ) return to_variant_view_s( prowData->m_vectorValue[uColumn] );

   std::size_t uExtra = (std::size_t)uColumn - prowData->m_vectorValue.size();
   if( uExtra < prowData->m_vectorExtraValue.size() ) return to_variant_view_s( prowData->m_vectorExtraValue[uExtra].m_value );
   return {};
}

/** ---------------------------------------------------------------------------
 * @brief Get cell value for column name or name for a value that only exists in the row
 * @param uRow index to row
 * @param stringName column name or name for extra value in row
 * @return gd::variant_view view for value, null view if name isn't found
*/
gd::variant_view table::cell_get_variant_view( uint64_t uRow, const std::string_view& stringName ) const
{                                                                                                  assert( uRow < get_row_count() );
   const row_data* prowData = get_row_data( uRow );
   unsigned uColumn = column_get_index( stringName );
   if( uColumn < prowData->m_vectorValue.size() ) return to_variant_view_s( prowData->m_vectorValue[uColumn] );
   for( const auto& valueExtra : prowData->m_vectorExtraValue )
   {
      if( valueExtra.m_stringName == stringName ) return to_variant_view_s( valueExtra.m_value );
   }
   return {};
}

/** ---------------------------------------------------------------------------
 * @brief Get values for all columns in row followed by extra values
 * @param uRow index to row
 * @return std::vector<gd::variant_view> views for values, valid while row is in the window
*/
std::vector<gd::variant_view> table::cell_get_variant_view( uint64_t uRow ) const
{                                                                                                  assert( uRow < get_row_count() );
   std::vector<gd::variant_view> vectorValue;
   const row_data* prowData = get_row_data( uRow );
   vectorValue.reserve( prowData->m_vectorValue.size() + prowData->m_vectorExtraValue.size() );
   for( const auto& valueStored : prowData->m_vectorValue ) { vectorValue.push_back( to_variant_view_s( valueStored ) ); }
   for( const auto& valueExtra : prowData->m_vectorExtraValue ) { vectorValue.push_back( to_variant_view_s( valueExtra.m_value ) ); }
   return vectorValue;
}

/** ---------------------------------------------------------------------------
 * @brief Get number of ascii characters needed to write the cell value as text
 * @param uRow index to row
 * @param uColumn index to column
 * @return unsigned number of characters, used by templates that format table data as text
*/
unsigned table::cell_get_length( uint64_t uRow, unsigned uColumn ) const noexcept
{
   auto variantviewValue = cell_get_variant_view( uRow, uColumn );
   return gd::variant::compute_ascii_size_s( (const gd::variant*)&variantviewValue );
}

/** ---------------------------------------------------------------------------
 * @brief Set value for column in row that is staged for writing
 * @param uRow index to row
 * @param uColumn index to column
 * @param variantviewValue value to store, pointers can't be stored
*/
void table::cell_set( uint64_t uRow, unsigned uColumn, const gd::variant_view& variantviewValue )
{                                                                                                  assert( is_writeable() == true ); assert( uRow < m_vectorRow.size() ); assert( uColumn < get_column_count() );
   if( store_value_s( variantviewValue, m_vectorRow[(std::size_t)uRow].m_vectorValue[uColumn] ) == false )
   {
      set_write_error( "Table storage cannot persist pointer values or unsupported variant types" );
   }
}

/** ---------------------------------------------------------------------------
 * @brief Set value by name, if name isn't a column the value is added to the row as an extra value
 * @param uRow index to row
 * @param stringName column name or name for extra value
 * @param variantviewValue value to store
*/
void table::cell_set( uint64_t uRow, const std::string_view& stringName, const gd::variant_view& variantviewValue )
{                                                                                                  assert( is_writeable() == true ); assert( uRow < m_vectorRow.size() );
   unsigned uColumn = column_get_index( stringName );
   if( uColumn < get_column_count() ) { cell_set( uRow, uColumn, variantviewValue ); return; }

   row_data& rowValue = m_vectorRow[(std::size_t)uRow];
   for( auto& valueExtra : rowValue.m_vectorExtraValue )                      // replace value if name is already used in row
   {
      if( valueExtra.m_stringName != stringName ) continue;
      if( store_value_s( variantviewValue, valueExtra.m_value ) == false ) set_write_error( "Table storage cannot persist pointer values or unsupported variant types" );
      return;
   }

   stored_extra_value valueExtra;
   valueExtra.m_stringName.assign( stringName.data(), stringName.size() );
   if( store_value_s( variantviewValue, valueExtra.m_value ) == false )
   {
      set_write_error( "Table storage cannot persist pointer values or unsupported variant types" );
      return;
   }
   rowValue.m_vectorExtraValue.push_back( std::move( valueExtra ) );
}

/** ---------------------------------------------------------------------------
 * @brief Set value for column and convert it to the type for the column if needed
 * @param uRow index to row
 * @param uColumn index to column
 * @param variantviewValue value to store
*/
void table::cell_set( uint64_t uRow, unsigned uColumn, const gd::variant_view& variantviewValue, tag_convert )
{                                                                                                  assert( uColumn < get_column_count() );
   unsigned uType = column_get_ctype( uColumn );
   if( variantviewValue.type_number() == ( uType & 0xff ) ) { cell_set( uRow, uColumn, variantviewValue ); return; }

   gd::variant variantConverted = variantviewValue.convert_to( uType );
   cell_set( uRow, uColumn, variantConverted.as_variant_view() );
}

/** ---------------------------------------------------------------------------
 * @brief Set value by name, converted to column type if name is a column
 * @param uRow index to row
 * @param stringName column name or name for extra value
 * @param variantviewValue value to store
*/
void table::cell_set( uint64_t uRow, const std::string_view& stringName, const gd::variant_view& variantviewValue, tag_convert )
{
   unsigned uColumn = column_get_index( stringName );
   if( uColumn < get_column_count() ) cell_set( uRow, uColumn, variantviewValue, tag_convert{} );
   else cell_set( uRow, stringName, variantviewValue );
}

// ## find ----------------------------------------------------------------------

/** ---------------------------------------------------------------------------
 * @brief Find first row where value in column matches, values are converted if types differ
 * @param uColumn index to column
 * @param uStartRow first row to check
 * @param uCount number of rows to check
 * @param variantviewFind value to find
 * @return int64_t index to first row with matching value, -1 if no row matches
*/
int64_t table::find( unsigned uColumn, uint64_t uStartRow, uint64_t uCount, const gd::variant_view& variantviewFind ) const
{
   uint64_t uEndRow = std::min( get_row_count(), uStartRow + uCount );
   for( uint64_t uRow = uStartRow; uRow < uEndRow; uRow++ )
   {
      if( cell_get_variant_view( uRow, uColumn ).compare_convert( variantviewFind ) == true ) return (int64_t)uRow;
   }
   return -1;
}

/** ---------------------------------------------------------------------------
 * @brief Find first row where value matches, name can be a column or an extra value found in rows
 * @param stringName column name or name for extra value
 * @param variantviewFind value to find
 * @return int64_t index to first row with matching value, -1 if no row matches
*/
int64_t table::find( const std::string_view& stringName, const gd::variant_view& variantviewFind ) const
{
   unsigned uColumn = column_get_index( stringName );
   if( uColumn < get_column_count() ) return find( uColumn, variantviewFind );

   for( uint64_t uRow = 0; uRow < get_row_count(); uRow++ )
   {
      if( cell_get_variant_view( uRow, stringName ).compare_convert( variantviewFind ) == true ) return (int64_t)uRow;
   }
   return -1;
}

// ## internal ------------------------------------------------------------------

/** ---------------------------------------------------------------------------
 * @brief Get values for row. Rows staged for writing are returned directly, rows in file are
 *        found in the window or read from disk. Last used row is first in window and the oldest row
 *        is removed when window is full.
 * @param uRow index to row
 * @return const row_data* pointer to row values, valid until the row clearis removed from the window
*/
const table::row_data* table::get_row_data( uint64_t uRow ) const
{                                                                                                  assert( uRow < get_row_count() );
   if( is_writeable() == true ) return &m_vectorRow[(std::size_t)uRow];

   for( auto it = m_listRowCache.begin(); it != m_listRowCache.end(); ++it )
   {
      if( it->m_uRow != uRow ) continue;
      if( it != m_listRowCache.begin() ) m_listRowCache.splice( m_listRowCache.begin(), m_listRowCache, it );
      return &m_listRowCache.front().m_row;
   }

   row_cache rowCache;
   rowCache.m_uRow = uRow;
   if( read_row_data( uRow, rowCache.m_row ) == false )
   {
                                                                                                   assert( false && "Unable to read table storage row" );
      m_uFlags |= eFlagError;
      m_stringError = "Unable to read table storage row " + std::to_string(uRow);      
      static const row_data rowEmpty_s;
      return &rowEmpty_s;
   }

   m_listRowCache.push_front( std::move( rowCache ) );
   while( m_listRowCache.size() > m_uWindowRows ) m_listRowCache.pop_back();
   return &m_listRowCache.front().m_row;
}

/** ---------------------------------------------------------------------------
 * @brief Read one row from disk. The row record is validated again because the file may have been changed after open.
 * @param uRow index to row
 * @param rowValue values for row
 * @return true if row was read, false if file is missing or the row record is corrupt
*/
bool table::read_row_data( uint64_t uRow, row_data& rowValue ) const
{                                                                                                  assert( uRow < m_vectorRowOffset.size() );
   if(m_ifstreamFile.is_open() == false)
   {
      m_ifstreamFile.open(m_stringPath, std::ios::binary);
      if(m_ifstreamFile.is_open() == false) return false;
   }
   m_ifstreamFile.clear();

   std::ifstream& ifstreamFile = m_ifstreamFile;
   file_close_guard guard_(ifstreamFile, is_keep_open()); // close on all errors

   if( ifstreamFile.is_open() == false ) return false;
   ifstreamFile.seekg( (std::streamoff)m_vectorRowOffset[(std::size_t)uRow], std::ios::beg );

   uint32_t uRowMagic = 0;
   uint64_t uIdentifier = 0;
   uint64_t uPreviousRecordSize = 0;
   uint64_t uPayloadSize = 0;
   uint32_t uBaseValueCount = 0;
   uint32_t uExtraValueCount = 0;
   if( read_value_s( ifstreamFile, uRowMagic ) == false || read_value_s( ifstreamFile, uIdentifier ) == false ||
       read_value_s( ifstreamFile, uPreviousRecordSize ) == false || read_value_s( ifstreamFile, uPayloadSize ) == false ||
       read_value_s( ifstreamFile, uBaseValueCount ) == false || read_value_s( ifstreamFile, uExtraValueCount ) == false ) { return false; }
   if( uRowMagic != row_magic_s() || uBaseValueCount != m_columns.size() || uPayloadSize > eMaximumRecordSize ) return false;

   std::vector<uint8_t> vectorPayload( (std::size_t)uPayloadSize );
   if( uPayloadSize != 0 )
   {
      ifstreamFile.read( reinterpret_cast<char*>( vectorPayload.data() ), (std::streamsize)uPayloadSize );
      if( ifstreamFile.gcount() != (std::streamsize)uPayloadSize ) return false;
   }

   rowValue.m_uIdentifier = uIdentifier;
   rowValue.m_vectorValue.reserve( uBaseValueCount );
   rowValue.m_vectorExtraValue.reserve( uExtraValueCount );
   std::size_t uPosition = 0;
   for( uint32_t uValue = 0; uValue < uBaseValueCount; uValue++ )
   {
      stored_value valueStored;
      std::string stringName;
      if( read_stored_value_s( vectorPayload, uPosition, stringName, valueStored ) == false || stringName.empty() == false ) return false;
      rowValue.m_vectorValue.push_back( std::move( valueStored ) );
   }
   for( uint32_t uValue = 0; uValue < uExtraValueCount; uValue++ )
   {
      stored_extra_value valueExtra;
      if( read_stored_value_s( vectorPayload, uPosition, valueExtra.m_stringName, valueExtra.m_value ) == false ) return false;
      rowValue.m_vectorExtraValue.push_back( std::move( valueExtra ) );
   }

   return uPosition == vectorPayload.size();
}

/** ---------------------------------------------------------------------------
 * @brief Remember the first error found while rows are added, commit reports it
 * @param stringError error text
*/
void table::set_write_error( const std::string_view& stringError )
{
   if( is_error() == true ) return;
   m_uFlags |= eFlagError;
   m_stringError.assign( stringError.data(), stringError.size() );
}

/** ---------------------------------------------------------------------------
 * @brief Store error and mark table as not open
 * @param stringError error text
 * @return std::pair<bool, std::string> false and the error text
*/
std::pair<bool, std::string> table::set_error( const std::string_view& stringError )
{
   set_open(false);
   m_uFlags |= eFlagError;
   m_stringError.assign( stringError.data(), stringError.size() );
   return { false, m_stringError };
}

_GD_TABLE_STORAGE_END
