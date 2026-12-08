// @FILE [tag: table, storage, playground] [description: disk backed table playground tests] [type: playground]

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "gd/gd_table_aggregate.h"
#include "gd/gd_table_arguments.h"
#include "gd/gd_table_column-buffer.h"
#include "gd/gd_table_storage.h"

#include "main.h"

#include "catch2/catch_amalgamated.hpp"

namespace {

/// Temporary files for the tests are placed in the ignore folder, folder is created if it doesn't exist
std::filesystem::path PATH_GetStorage_g( const std::string_view& stringName )
{
   std::filesystem::path pathFolder = FOLDER_GetRoot_g( "target/TOOLS/FileCleaner/playground/ignore" );
   std::filesystem::create_directories( pathFolder );
   return pathFolder / std::string( stringName );
}

/// Works for any table with the common table interface, used to check that storage table can replace other tables
template<typename TABLE>
uint64_t SUM_GetFirstColumn_g( const TABLE& table_ )
{
   uint64_t uSum = 0;
   for( uint64_t uRow = 0; uRow < table_.get_row_count(); uRow++ ) { uSum += table_.cell_get_variant_view( uRow, 0u ).as_uint64(); }
   return uSum;
}

/// Create a table with a number sequence in first column and text in second column
std::string STORAGE_CreateSequence_g( const std::string_view& stringName, uint64_t uRowCount, std::size_t uWindowRows )
{
   std::string stringPath = PATH_GetStorage_g( stringName ).string();
   gd::table::storage::table tableStorage;
   REQUIRE( tableStorage.create( stringPath, uWindowRows ).first == true );
   tableStorage.column_add( "uint64", 0, "number" );
   tableStorage.column_add( "rstring", 0, "text" );
   REQUIRE( tableStorage.prepare().first == true );
   for( uint64_t uRow = 0; uRow < uRowCount; uRow++ )
   {
      std::string stringText = "row " + std::to_string( uRow );
      tableStorage.row_add( { uRow, gd::variant_view( std::string_view( stringText ) ) } );
   }
   REQUIRE( tableStorage.commit().first == true );
   return stringPath;
}

} // namespace

TEST_CASE( "[table-storage] mixed rows persist and use a configurable window", "[table-storage]" )
{
   std::string stringPath = PATH_GetStorage_g( "mixed.gdt" ).string();

   gd::table::storage::table tableStorage;
   auto pairCreate = tableStorage.create( stringPath, 2 );
   REQUIRE( pairCreate.first == true );

   tableStorage.column_add( "uint64", 0, "identifier" );
   tableStorage.column_add( "rstring", 128, "name" );
   tableStorage.column_add( "binary", 32, "data" );
   REQUIRE( tableStorage.prepare().first == true );

   const std::vector<uint8_t> vectorData1{ 1, 3, 5, 7 };
   const std::vector<uint8_t> vectorData2{ 2, 4, 6, 8 };

   uint64_t uRow1 = tableStorage.row_add_one();
   tableStorage.row_set_identifier( uRow1, 101 );
   tableStorage.row_set( uRow1, { 11ULL, gd::variant_view( std::string_view{ "first" } ), gd::variant_view( vectorData1.data(), vectorData1.size(), gd::types::tag_binary{} ) } );
   tableStorage.cell_set( uRow1, "description", gd::variant_view( std::string_view{ "row local" } ) );

   uint64_t uRow2 = tableStorage.row_add_one();
   tableStorage.row_set_identifier( uRow2, 202 );
   tableStorage.row_set( uRow2, { 22ULL, gd::variant_view( std::string_view{ "second" } ), gd::variant_view( vectorData2.data(), vectorData2.size(), gd::types::tag_binary{} ) }, gd::table::tag_convert{} );

   uint64_t uRow3 = tableStorage.row_add_one();
   tableStorage.row_set_identifier( uRow3, 303 );
   tableStorage.row_set( uRow3, { 33ULL, gd::variant_view( std::string_view{ "third" } ) } );
   tableStorage.cell_set_null( uRow3, "data" );

   auto pairCommit = tableStorage.commit();
   REQUIRE( pairCommit.first == true );
   REQUIRE( tableStorage.is_open() == true );
   REQUIRE( tableStorage.is_writeable() == false );
   REQUIRE( tableStorage.get_row_count() == 3 );
   REQUIRE( tableStorage.cell_get_variant_view( 0, "name" ).as_string_view() == "first" );
   REQUIRE( tableStorage.cell_get_variant_view( 1, "name" ).as_string_view() == "second" );
   REQUIRE( tableStorage.get_cached_row_count() <= 2 );
   REQUIRE( tableStorage.cell_get_variant_view( 2, "name" ).as_string_view() == "third" );
   REQUIRE( tableStorage.get_cached_row_count() == 2 );

   gd::table::storage::table tableReader;
   auto pairOpen = tableReader.open( stringPath, 1 );
   REQUIRE( pairOpen.first == true );
   REQUIRE( tableReader.row_get_identifier( 0 ) == 101 );
   REQUIRE( tableReader.row_get_identifier( 2 ) == 303 );
   REQUIRE( tableReader.cell_get_variant_view( 0, 0 ).as_uint64() == 11 );
   REQUIRE( tableReader.cell_get_variant_view( 0, "description" ).as_string_view() == "row local" );
   REQUIRE( tableReader.cell_get_variant_view( 1, "description" ).is_null() == true );
   REQUIRE( tableReader.cell_is_null( 2, "data" ) == true );
   REQUIRE( tableReader.get_cached_row_count() == 1 );

   auto iteratorForward = tableReader.begin();
   REQUIRE( iteratorForward.cell_get_variant_view( "name" ).as_string_view() == "first" );
   ++iteratorForward;
   REQUIRE( iteratorForward.cell_get_variant_view( "name" ).as_string_view() == "second" );
   --iteratorForward;
   REQUIRE( iteratorForward.get_row() == 0 );
   REQUIRE( tableReader.row_get_next( 0 ) == 1 );
   REQUIRE( tableReader.row_get_previous( 1 ) == 0 );

   auto spanData = tableReader.cell_get_variant_view( 0, "data" ).as_binary_view();
   REQUIRE( std::vector<uint8_t>( spanData.begin(), spanData.end() ) == vectorData1 );
   std::filesystem::remove( stringPath );
}

TEST_CASE( "[table-storage] walk forward and backward with a small window", "[table-storage]" )
{
   const uint64_t uRowCount = 100;
   std::string stringPath = STORAGE_CreateSequence_g( "sequence.gdt", uRowCount, 4 );

   gd::table::storage::table tableReader;
   REQUIRE( tableReader.open( stringPath, 4 ).first == true );
   REQUIRE( tableReader.get_row_count() == uRowCount );
   REQUIRE( tableReader.get_window_rows() == 4 );

   // ## walk forward, only rows in the window are kept in memory
   uint64_t uExpected = 0;
   for( int64_t iRow = 0; iRow != -1; iRow = tableReader.row_get_next( (uint64_t)iRow ) )
   {
      REQUIRE( tableReader.cell_get_variant_view( (uint64_t)iRow, "number" ).as_uint64() == uExpected );
      REQUIRE( tableReader.get_cached_row_count() <= 4 );
      uExpected++;
   }
   REQUIRE( uExpected == uRowCount );

   // ## walk backward from last row
   for( int64_t iRow = (int64_t)tableReader.get_row_back(); iRow != -1; iRow = tableReader.row_get_previous( (uint64_t)iRow ) )
   {
      uExpected--;
      REQUIRE( tableReader.cell_get_variant_view( (uint64_t)iRow, 0u ).as_uint64() == uExpected );
      REQUIRE( tableReader.cell_get_variant_view( (uint64_t)iRow, "text" ).as_string() == "row " + std::to_string( uExpected ) );
   }
   REQUIRE( uExpected == 0 );

   // ## window grows or shrinks when changed
   tableReader.set_window_rows( 2 );
   REQUIRE( tableReader.get_cached_row_count() == 2 );
   tableReader.set_window_rows( 0 );
   REQUIRE( tableReader.get_window_rows() == 1 );
   REQUIRE( tableReader.get_cached_row_count() == 1 );

   // ## rows that are used are kept in window, no new rows are cached when reading the same row
   tableReader.set_window_rows( 3 );
   tableReader.cell_get_variant_view( 10, 0u );
   tableReader.cell_get_variant_view( 11, 0u );
   tableReader.cell_get_variant_view( 10, 0u );
   tableReader.cell_get_variant_view( 12, 0u );
   REQUIRE( tableReader.get_cached_row_count() == 3 );

   // ## iterate rows with iterators, both directions
   auto itRow = tableReader.row_end();
   uint64_t uCount = 0;
   while( itRow != tableReader.row_begin() )
   {
      --itRow;
      REQUIRE( itRow.cell_get_variant_view( 0u ).as_uint64() == uRowCount - 1 - uCount );
      uCount++;
   }
   REQUIRE( uCount == uRowCount );
   REQUIRE( ( tableReader.row_end() - tableReader.row_begin() ) == (std::ptrdiff_t)uRowCount );
   REQUIRE( ( tableReader.row_begin() + 5 ).get_row() == 5 );

   std::filesystem::remove( stringPath );
}

TEST_CASE( "[table-storage] different value types are stored and read back", "[table-storage]" )
{
   std::string stringPath = PATH_GetStorage_g( "types.gdt" ).string();

   gd::table::storage::table tableStorage;
   REQUIRE( tableStorage.create( stringPath ).first == true );
   tableStorage.column_add( { { "int32", 0, "i32" }, { "int64", 0, "i64" }, { "double", 0, "d" }, { "bool", 0, "b" }, { "utf8", 32, "text" } }, gd::table::tag_type_name{} );
   REQUIRE( tableStorage.prepare().first == true );
   REQUIRE( tableStorage.get_column_count() == 5 );
   REQUIRE( tableStorage.column_get_index( "d" ) == 2 );

   tableStorage.row_add( { gd::variant_view( (int32_t)-5 ), gd::variant_view( (int64_t)-9000000000LL ), gd::variant_view( 3.25 ), gd::variant_view( true ), gd::variant_view( std::string_view( "åäö text" ) ) } );
   tableStorage.row_add( { gd::variant_view( (int32_t)7 ), gd::variant_view( (int64_t)8 ), gd::variant_view( -0.5 ), gd::variant_view( false ), gd::variant_view( std::string_view( "" ) ) } );
   REQUIRE( tableStorage.commit().first == true );

   gd::table::storage::table tableReader;
   REQUIRE( tableReader.open( stringPath ).first == true );
   REQUIRE( tableReader.get_column_count() == 5 );
   REQUIRE( tableReader.column_get_name( 3 ) == "b" );
   REQUIRE( tableReader.cell_get<int32_t>( 0, 0 ) == -5 );
   REQUIRE( tableReader.cell_get<int64_t>( 0, 1 ) == -9000000000LL );
   REQUIRE( tableReader.cell_get<double>( 0, 2 ) == 3.25 );
   REQUIRE( tableReader.cell_get<bool>( 0, 3 ) == true );
   REQUIRE( tableReader.cell_get_variant_view( 0, "text" ).as_string() == "åäö text" );
   REQUIRE( tableReader.cell_get<int32_t>( 1, 0 ) == 7 );
   REQUIRE( tableReader.cell_get<double>( 1, 2 ) == -0.5 );
   REQUIRE( tableReader.cell_get<bool>( 1, 3 ) == false );
   REQUIRE( tableReader.cell_get_variant_view( 1, "text" ).as_string().empty() == true );

   // ## find rows, values are converted if types differ
   REQUIRE( tableReader.find( "i32", gd::variant_view( (int32_t)7 ) ) == 1 );
   REQUIRE( tableReader.find( 2u, gd::variant_view( 3.25 ) ) == 0 );
   REQUIRE( tableReader.find( "i32", gd::variant_view( (int32_t)99 ) ) == -1 );

   // ## the vector with all values for a row
   auto vectorRow = tableReader[1];
   REQUIRE( vectorRow.size() == 5 );
   REQUIRE( vectorRow[0].as_int() == 7 );
   std::filesystem::remove( stringPath );
}

TEST_CASE( "[table-storage] rows can have extra named values", "[table-storage]" )
{
   std::string stringPath = PATH_GetStorage_g( "extra.gdt" ).string();

   gd::table::storage::table tableStorage;
   REQUIRE( tableStorage.create( stringPath ).first == true );
   tableStorage.column_add( "uint32", 0, "id" );
   REQUIRE( tableStorage.prepare().first == true );

   tableStorage.row_add( { 1u } );
   tableStorage.row_add( { 2u } );
   tableStorage.row_add( { 3u } );
   tableStorage.row_set( 1, std::vector<std::pair<std::string_view, gd::variant_view>>{ { "comment", gd::variant_view( std::string_view( "only on row 1" ) ) }, { "extra", gd::variant_view( (int32_t)42 ) } } );
   tableStorage.cell_set( 1, "comment", gd::variant_view( std::string_view( "replaced" ) ) );   // same name replaces the value
   REQUIRE( tableStorage.commit().first == true );

   REQUIRE( tableStorage.get_column_count() == 1 );                      // extra values are not columns
   REQUIRE( tableStorage.cell_get_variant_view( 1, "comment" ).as_string() == "replaced" );
   REQUIRE( tableStorage.cell_get_variant_view( 1, "extra" ).as_int() == 42 );
   REQUIRE( tableStorage.cell_get_variant_view( 0, "comment" ).is_null() == true );
   REQUIRE( tableStorage.cell_get_variant_view( 2, "extra" ).is_null() == true );
   REQUIRE( tableStorage.cell_get_variant_view( 1, 1u ).as_string() == "replaced" );        // extra values follow the columns
   REQUIRE( tableStorage.cell_get_variant_view( 1 ).size() == 3 );
   REQUIRE( tableStorage.cell_get_variant_view( 0 ).size() == 1 );
   REQUIRE( tableStorage.find( "extra", gd::variant_view( (int32_t)42 ) ) == 1 );
   std::filesystem::remove( stringPath );
}

TEST_CASE( "[table-storage] can replace other tables in templates", "[table-storage]" )
{
   std::vector<std::tuple<std::string_view, unsigned, std::string_view>> vectorColumn{ { "uint64", 0, "number" }, { "rstring", 0, "text" } };
   gd::table::dto::table tableSource( 0u, vectorColumn, gd::table::tag_prepare{} );
   for( uint64_t uRow = 1; uRow <= 20; uRow++ )
   {
      tableSource.row_add_one();
      tableSource.cell_set( tableSource.get_row_back(), 0u, gd::variant_view( uRow ) );
      tableSource.cell_set( tableSource.get_row_back(), 1u, gd::variant_view( std::string_view( "value" ) ) );
   }

   std::string stringPath = PATH_GetStorage_g( "from-table.gdt" ).string();
   gd::table::storage::table tableStorage;
   auto pairCreate = tableStorage.create( stringPath, tableSource, 3 );   // copy all columns and rows from other table
   INFO( pairCreate.second );
   REQUIRE( pairCreate.first == true );
   REQUIRE( tableStorage.get_row_count() == tableSource.get_row_count() );
   REQUIRE( tableStorage.get_column_count() == tableSource.get_column_count() );
   REQUIRE( tableStorage.column_get_name( 1 ) == "text" );

   REQUIRE( SUM_GetFirstColumn_g( tableSource ) == 210 );
   REQUIRE( SUM_GetFirstColumn_g( tableStorage ) == 210 );

   // ## aggregate works with the table because it uses the same methods as the other tables
   gd::table::aggregate<gd::table::storage::table> aggregateStorage( &tableStorage );
   REQUIRE( aggregateStorage.sum<uint64_t>( 0u ) == 210 );
   REQUIRE( aggregateStorage.count_not_null( 1u ) == 20 );
   REQUIRE( aggregateStorage.max( 1u, gd::table::tag_length{} ) == 5 );

   // ## row, rows and columns helpers
   uint64_t uCount = 0;
   for( auto itRow = tableStorage.row_begin(); itRow != tableStorage.row_end(); ++itRow )
   {
      auto row_ = *itRow;
      REQUIRE( row_.cell_get_variant_view( 0u ).as_uint64() == uCount + 1 );
      uCount++;
   }
   REQUIRE( uCount == 20 );
   REQUIRE( tableStorage.columns().size() == 2 );
   REQUIRE( tableStorage.rows().size() == 20 );

   std::filesystem::remove( stringPath );
}

TEST_CASE( "[table-storage] several readers can use the same file", "[table-storage]" )
{
   std::string stringPath = STORAGE_CreateSequence_g( "shared.gdt", 30, 2 );

   gd::table::storage::table tableReader1;
   gd::table::storage::table tableReader2;
   REQUIRE( tableReader1.open( stringPath, 2 ).first == true );
   REQUIRE( tableReader2.open( stringPath, 5 ).first == true );

   for( uint64_t uRow = 0; uRow < 30; uRow++ )
   {
      REQUIRE( tableReader1.cell_get_variant_view( uRow, 0u ).as_uint64() == uRow );
      REQUIRE( tableReader2.cell_get_variant_view( 29 - uRow, 0u ).as_uint64() == 29 - uRow );
   }
   REQUIRE( tableReader1.get_cached_row_count() == 2 );
   REQUIRE( tableReader2.get_cached_row_count() == 5 );
   std::filesystem::remove( stringPath );
}

TEST_CASE( "[table-storage] rejects invalid usage and invalid files", "[table-storage]" )
{
   // ## not a table file
   std::filesystem::path pathInvalid = PATH_GetStorage_g( "invalid.gdt" );
   {
      std::ofstream ofstreamInvalid( pathInvalid, std::ios::binary );
      ofstreamInvalid << "not a table";
   }

   gd::table::storage::table tableStorage;
   auto pairOpen = tableStorage.open( pathInvalid.string() );
   REQUIRE( pairOpen.first == false );
   REQUIRE( pairOpen.second.empty() == false );
   REQUIRE( tableStorage.get_error().empty() == false );
   REQUIRE( tableStorage.is_open() == false );
   REQUIRE( tableStorage.open( PATH_GetStorage_g( "missing.gdt" ).string() ).first == false );
   REQUIRE( tableStorage.open( "" ).first == false );
   std::filesystem::remove( pathInvalid );

   // ## truncated file, last row record isn't complete
   std::string stringPath = STORAGE_CreateSequence_g( "truncated.gdt", 5, 2 );
   auto uFileSize = std::filesystem::file_size( stringPath );
   std::filesystem::resize_file( stringPath, uFileSize - 3 );
   REQUIRE( tableStorage.open( stringPath ).first == false );

   // ## corrupt row record, magic for the second row record is changed so the record chain is broken
   stringPath = STORAGE_CreateSequence_g( "corrupt.gdt", 5, 2 );
   {
      std::fstream fstreamFile( stringPath, std::ios::binary | std::ios::in | std::ios::out );
      std::string stringContent( ( std::istreambuf_iterator<char>( fstreamFile ) ), std::istreambuf_iterator<char>() );
      auto uFirst = stringContent.find( "ROW1" );                       // row records start with the row magic
      REQUIRE( uFirst != std::string::npos );
      auto uSecond = stringContent.find( "ROW1", uFirst + 1 );
      REQUIRE( uSecond != std::string::npos );
      fstreamFile.clear();
      fstreamFile.seekp( (std::streamoff)uSecond );
      fstreamFile.put( 'X' );
   }
   REQUIRE( tableStorage.open( stringPath ).first == false );
   REQUIRE( tableStorage.get_error().empty() == false );
   std::filesystem::remove( stringPath );
   std::filesystem::remove( PATH_GetStorage_g( "truncated.gdt" ) );

   // ## commit needs prepare and a table that is created
   gd::table::storage::table tableCommit;
   REQUIRE( tableCommit.commit().first == false );
   REQUIRE( tableCommit.create( PATH_GetStorage_g( "never.gdt" ).string() ).first == true );
   REQUIRE( tableCommit.commit().first == false );
   REQUIRE( tableCommit.create( "" ).first == false );

   // ## pointer values can't be stored, commit reports the error and no file is created
   std::string stringPointer = PATH_GetStorage_g( "pointer.gdt" ).string();
   std::filesystem::remove( stringPointer );
   gd::table::storage::table tablePointer;
   REQUIRE( tablePointer.create( stringPointer ).first == true );
   tablePointer.column_add( "uint64", 0, "id" );
   REQUIRE( tablePointer.prepare().first == true );
   int iValue = 1;
   tablePointer.row_add_one();
   tablePointer.cell_set( 0, 0u, gd::variant_view( (void*)&iValue ) );
   REQUIRE( tablePointer.commit().first == false );
   REQUIRE( tablePointer.get_error().empty() == false );
   REQUIRE( std::filesystem::exists( stringPointer ) == false );
}

TEST_CASE( "[table-storage] data travels from dto table through storage and arguments table and back", "[table-storage]" )
{
   std::string stringPath = PATH_GetStorage_g( "roundtrip.gdt" ).string();

   // ## start with a dto table that holds the data in memory
   std::vector<std::tuple<std::string_view, unsigned, std::string_view>> vectorColumn{ { "uint64", 0, "number" }, { "rstring", 0, "text" } };
   gd::table::dto::table tableDto( 0u, vectorColumn, gd::table::tag_prepare{} );
   const uint64_t uRowCount = 12;
   for( uint64_t uRow = 0; uRow < uRowCount; uRow++ )
   {
      uint64_t uNewRow = tableDto.row_add_one();
      tableDto.cell_set( uNewRow, 0u, gd::variant_view( uRow * 3 ) );
      tableDto.cell_set( uNewRow, 1u, gd::variant_view( std::string_view( "value " + std::to_string( uRow ) ) ) );
   }

   // ## one create copies all columns and rows from the dto table into the storage table, the file is saved in the ignore folder
   gd::table::storage::table tableStorage;
   auto pairCreate = tableStorage.create( stringPath, tableDto, 3 );
   INFO( pairCreate.second );
   REQUIRE( pairCreate.first == true );
   REQUIRE( tableStorage.get_row_count() == uRowCount );
   REQUIRE( tableStorage.get_column_count() == 2 );

   // ## read the data back from the storage table
   gd::table::storage::table tableReader;
   REQUIRE( tableReader.open( stringPath, 3 ).first == true );
   REQUIRE( tableReader.get_row_count() == uRowCount );

   // ## move each row from the storage table into the arguments table
   gd::table::arguments::table tableArguments( 0u, vectorColumn, gd::table::tag_prepare{} );
   for( uint64_t uRow = 0; uRow < uRowCount; uRow++ )
   {
      uint64_t uNewRow = tableArguments.row_add_one();
      tableArguments.cell_set( uNewRow, 0u, tableReader.cell_get_variant_view( uRow, 0u ) );
      tableArguments.cell_set( uNewRow, 1u, tableReader.cell_get_variant_view( uRow, 1u ) );
   }
   REQUIRE( tableArguments.get_row_count() == uRowCount );

   // ## move the data from the arguments table back into a new dto table
   gd::table::dto::table tableDtoBack( 0u, vectorColumn, gd::table::tag_prepare{} );
   for( uint64_t uRow = 0; uRow < uRowCount; uRow++ )
   {
      std::vector<gd::variant_view> vectorRow;
      for( unsigned uColumn = 0; uColumn < tableArguments.get_column_count(); uColumn++ )
      {
         vectorRow.push_back( tableArguments.cell_get_variant_view( uRow, uColumn ) );
      }
      tableDtoBack.row_add( vectorRow );
   }

   // ## the data matches all the way around, dto -> storage file -> arguments -> dto
   REQUIRE( tableDtoBack.get_row_count() == uRowCount );
   for( uint64_t uRow = 0; uRow < uRowCount; uRow++ )
   {
      REQUIRE( tableDtoBack.cell_get_variant_view( uRow, 0u ).as_uint64() == uRow * 3 );
      REQUIRE( tableDtoBack.cell_get_variant_view( uRow, 1u ).as_string_view() == "value " + std::to_string( uRow ) );
   }
   REQUIRE( SUM_GetFirstColumn_g( tableDto ) == SUM_GetFirstColumn_g( tableArguments ) );
   REQUIRE( SUM_GetFirstColumn_g( tableArguments ) == 198 );   // 0 + 3 + 6 + ... + 33

   std::filesystem::remove( stringPath );
}
