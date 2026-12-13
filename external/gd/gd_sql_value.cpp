// @FILE [tag: gd, sql, value] [pattern: value] [summary: Sql functions working on sql values in sql expressions] [type: source] [name: gd_sql_value.cpp]

/**
 * \file gd_sql_value.cpp
 * 
 * \brief Sql functions working on sql values in sql expressions
 * 
 */


#include <stdlib.h>

#include "gd_binary.h"
#include "gd_utf8.h"
#include "gd_parse.h"

#include "gd_sql_value.h"


#if defined( __clang__ )
   #pragma clang diagnostic ignored "-Wswitch"
   #pragma clang diagnostic ignored "-Wformat"
   #pragma clang diagnostic ignored "-Wdeprecated-declarations"
   #elif defined( __GNUC__ )
   #pragma GCC diagnostic ignored "-Wswitch"
   #pragma GCC diagnostic ignored "-Wformat"
#elif defined( _MSC_VER )
   #pragma warning( disable : 4996 6001 6255 )
#endif



_GD_SQL_QUERY_BEGIN

char iBeginBrace_g   = '{';
char iEndBrace_g     = '}';
char iQuestion_g     = '?';
char iSemicolon_g    = ';';

const int iSprintfBufferSize_g = 32;

/** ---------------------------------------------------------------------------
 * @brief Append ascii text to string as utf8
 * @param pbszAscii ascii text appended to string as utf8
 * @param stringSql string that gets ascii text formated as utf8
*/
void append_ascii( const uint8_t* pbszAscii, std::string& stringSql )
{
   uint8_t pbUtf8[2];

   while( *pbszAscii )
   {
      if( *pbszAscii < 0x80 )
      {
         if( *pbszAscii != '\'' ) stringSql += (char)*pbszAscii;
         else                     stringSql += std::string_view{"''"};
      }
      else
      {
          gd::utf8::convert( *pbszAscii, pbUtf8 );
          stringSql.append( (const char*)pbUtf8, 2 );
      }
      pbszAscii++;
   }
}

/** ---------------------------------------------------------------------------
 * @brief Append ascii text to string as utf8
 * @param pbszAscii ascii text appended to string as utf8
 * @param uLength ascii text length
 * @param stringSql string that gets ascii text formated as utf8
*/
void append_ascii( const uint8_t* pbszAscii, size_t uLength, std::string& stringSql )
{
   uint8_t pbUtf8[2];

   decltype( pbszAscii ) puEnd = pbszAscii + uLength;

   while( pbszAscii < puEnd )
   {
      if( *pbszAscii < 0x80 )
      {
         if( *pbszAscii != '\'' ) stringSql += (char)*pbszAscii;
         else                     stringSql += std::string_view{"''"};
      }
      else
      {
          gd::utf8::convert( *pbszAscii, pbUtf8 );
          stringSql.append( (const char*)pbUtf8, 2 );
      }
      pbszAscii++;
   }
}


/** ---------------------------------------------------------------------------
 * @brief Append utf8 (that is the default) text to string object
 * @param pbszUft8 utf8 formated text appended to text
 * @param stringSql utf8 text is appended to string
 */
void append_utf8( const uint8_t* pbszUft8, std::string& stringSql )
{
   while( *pbszUft8 )
   {
      if( *pbszUft8 != '\'' ) stringSql += (char)*pbszUft8;
      else                    stringSql += std::string_view{"''"};

      pbszUft8++;
   }
}

/** ---------------------------------------------------------------------------
 * @brief Append utf8 (that is the default) text to string object
 * @param pbszUft8 utf8 formated text appended to text
 * @param uLength utf8 text length
 * @param stringSql utf8 text is appended to string
 */
void append_utf8( const uint8_t* puUft8, std::size_t uLength, std::string& stringSql )
{                                                                                                  assert( uLength < 100'000'000 ); // realistic?
   const uint8_t* puPosition = puUft8;
      const uint8_t* puEnd = puUft8 + uLength;
   while( puPosition < puEnd )
   {
      if( *puPosition != '\'' ) stringSql += (char)*puPosition;
      else                      stringSql += std::string_view{"''"};

      puPosition++;
   }
}


static const uint8_t binary_pszHEX_s[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };
                                  

//inline void append_binary( uint8_t* puPosition, uint8_t* puBytes, unsigned uLength )
inline void append_binary( const uint8_t* puBinary, unsigned uLength, std::string& stringSql )
{
   const unsigned STACK_SIZE = 1024;

   uint8_t* puBuffer; // temporary storage for hexadecimal binary text
   const uint8_t* puBytes = puBinary + uLength;// set to end
   const uint8_t* puBytesStop = puBinary; 

   unsigned uSize = uLength * 2;                                               // two characters for each byte !!!

   if( uLength > STACK_SIZE ) puBuffer = new uint8_t[uSize];
   else                       puBuffer = (uint8_t*)alloca( uSize );

   uint8_t* puPosition = puBuffer + uSize;                                     // set to buffer end

   // optimize, align for 4 byte sections
   for( unsigned int u = uLength % 4; u > 0; u--  )
   {
      puBytes--;
      puPosition--;
      *puPosition = binary_pszHEX_s[*puBytes & 0x0F];
      puPosition--;
      *puPosition = binary_pszHEX_s[(*puBytes & 0xF0) >> 4];
   }

   // ## copy four bytes for each loop iteration to speed up and simplify for
   //    compiler and cpu to do it's optimization.
   while( puBytes != puBytesStop )
   {
      puBytes--;
      puPosition--;
      *puPosition = binary_pszHEX_s[*puBytes & 0x0F];
      puPosition--;
      *puPosition = binary_pszHEX_s[(*puBytes & 0xF0) >> 4];

      puBytes--;
      puPosition--;
      *puPosition = binary_pszHEX_s[*puBytes & 0x0F];
      puPosition--;
      *puPosition = binary_pszHEX_s[(*puBytes & 0xF0) >> 4];

      puBytes--;
      puPosition--;
      *puPosition = binary_pszHEX_s[*puBytes & 0x0F];
      puPosition--;
      *puPosition = binary_pszHEX_s[(*puBytes & 0xF0) >> 4];

      puBytes--;
      puPosition--;
      *puPosition = binary_pszHEX_s[*puBytes & 0x0F];
      puPosition--;
      *puPosition = binary_pszHEX_s[(*puBytes & 0xF0) >> 4];
   }

   stringSql.append( (const char*)puBuffer, uSize );

   if( uLength > STACK_SIZE ) delete [] puBuffer;                              // delete heap memory if more than allowed stack size
}


/** ---------------------------------------------------------------------------
 * @brief Append variant value to string in a format that works for sql
 * @param variantValue value added to string as string
 * @param stringSql string value is appended to with sql rules
*/
void append_g( const gd::variant& variantValue, std::string& stringSql )
{
   using namespace gd::variant_type;

   size_t uSize = 0; // if value is added from buffer then size has number of bytes to copy
   //char pbszBuffer[sizeof "-9223372036854775808_"]; // buffer used to convert numbers
   char pbszBuffer[iSprintfBufferSize_g];

   const gd::variant::value& value = variantValue.m_V; // get union from variant value

   auto uType = variantValue.type_number();
   switch( uType )
   {
   case eTypeNumberUnknown: 
      memcpy( pbszBuffer, "NULL", sizeof "NULL");
      uSize = 4;
      break;
   case eTypeNumberBit:
   case eTypeNumberBool:
      *pbszBuffer = value.b != 0 ? '1' : '0';
      uSize = 1;
      break;
   case eTypeNumberInt8: 
   {
      auto p_ = gd::utf8::itoa( (int32_t)value.int8, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberUInt8: 
   {
      auto p_ = gd::utf8::utoa( (uint32_t)value.uint8, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberInt16: 
   {
      auto p_ = gd::utf8::itoa( (int32_t)value.int16, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberUInt16: 
   {
      auto p_ = gd::utf8::utoa( (uint32_t)value.uint16, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberInt32: 
   {
      auto p_ = gd::utf8::itoa( (int32_t)value.int32, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberUInt32: 
   {
      auto p_ = gd::utf8::utoa( (uint32_t)value.int32, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberInt64: 
   {
      auto p_ = gd::utf8::itoa( (int64_t)value.int64, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberUInt64: 
   {
      auto p_ = gd::utf8::utoa( (uint64_t)value.uint64, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;
   }
   break;
   case eTypeNumberFloat: 
   {
      uSize = ::sprintf( pbszBuffer, "%f", value.f );
   }
   break;
   case eTypeNumberDouble: 
   {
      uSize = ::sprintf( pbszBuffer, "%.17g", value.d );
   }
   break;
   case eTypeNumberGuid: 
   {
      append_binary( (uint8_t*)value.pb, 16, stringSql );
   }
   break;
   case eTypeNumberString: 
   {
      stringSql += '\'';
      append_ascii( (uint8_t*)value.pb, variantValue.length(), stringSql );
      stringSql += '\'';
   }
   break;
   case eTypeNumberUtf8String: 
   {
      stringSql += '\'';
      append_utf8( (uint8_t*)value.pb, stringSql );
      stringSql += '\'';
   }
   break;
   case eTypeNumberBinary: 
   {
      append_binary( (uint8_t*)value.pb, variantValue.length(), stringSql );
   }
   break;

      
/*
   case eTypeNumberWString     : return *m_V.pwsz != L'\0' ? true : false;
*/
   default:                                                                      assert( false );
   }

   if( uSize != 0 ) { stringSql.append( pbszBuffer, uSize ); };

}


/** ---------------------------------------------------------------------------
 * @brief Append variant_view value to string in a format that works for sql
 * @param variantValue value added to string as string
 * @param stringSql string value is appended to with sql rules
*/
void append_g( const gd::variant_view& variantValue, std::string& stringSql )
{
   using namespace gd::variant_type;

   size_t uSize = 0; // if value is added from buffer then size has number of bytes to copy
   //char pbszBuffer[sizeof "-9223372036854775808_"]; // buffer used to convert numbers
   char pbszBuffer[iSprintfBufferSize_g];

   const gd::variant_view::value& value = variantValue.m_V; // get union from variant value

   auto uType = variantValue.type_number();
   switch( uType )
   {
   case eTypeNumberUnknown: 
      memcpy( pbszBuffer, "NULL", sizeof "NULL");
      uSize = 4;
      break;
   case eTypeNumberBit:
   case eTypeNumberBool:
      *pbszBuffer = value.b != 0 ? '1' : '0';
      uSize = 1;
      break;
   case eTypeNumberInt8: 
   {
      auto p_ = gd::utf8::itoa( (int32_t)value.int8, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberUInt8: 
   {
      auto p_ = gd::utf8::utoa( (uint32_t)value.uint8, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberInt16: 
   {
      auto p_ = gd::utf8::itoa( (int32_t)value.int16, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberUInt16: 
   {
      auto p_ = gd::utf8::utoa( (uint32_t)value.uint16, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberInt32: 
   {
      auto p_ = gd::utf8::itoa( (int32_t)value.int32, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberUInt32: 
   {
      auto p_ = gd::utf8::utoa( (uint32_t)value.int32, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberInt64: 
   {
      auto p_ = gd::utf8::itoa( (int64_t)value.int64, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberUInt64: 
   {
      auto p_ = gd::utf8::utoa( (uint64_t)value.uint64, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;
   }
   break;
   case eTypeNumberFloat: 
   {
      uSize = ::sprintf( pbszBuffer, "%f", value.f );
   }
   break;
   case eTypeNumberDouble: 
   {
      uSize = ::sprintf( pbszBuffer, "%.17g", value.d );
   }
   break;
   case eTypeNumberGuid: 
   {
      append_binary( (uint8_t*)value.pb, 16, stringSql );
   }
   break;
   case eTypeNumberString: 
   {
      stringSql += '\'';
      append_ascii( (uint8_t*)value.pb, variantValue.length(), stringSql );
      stringSql += '\'';
   }
   break;
   case eTypeNumberUtf8String: 
   {
      stringSql += '\'';
      append_utf8( (uint8_t*)value.pb, variantValue.length(), stringSql);
      stringSql += '\'';
   }
   break;
   case eTypeNumberBinary: 
   {
      append_binary( (uint8_t*)value.pb, variantValue.length(), stringSql );
   }
   break;
      
/*
   case eTypeNumberWString     : return *m_V.pwsz != L'\0' ? true : false;
*/
   default:                                                                    assert( false );
   }

   if( uSize != 0 ) { stringSql.append( pbszBuffer, uSize ); };

}

/** ---------------------------------------------------------------------------
 * @brief Append variant_view value to string in a format that works for sql
 * @param variantValue value added to string as string
 * @param stringSql string value is appended to with sql rules
*/
void append_g( const gd::variant_view& variantValue, std::string& stringSql, tag_raw )
{
   using namespace gd::variant_type;

   size_t uSize = 0; // if value is added from buffer then size has number of bytes to copy
   //char pbszBuffer[sizeof "-9223372036854775808_"]; // buffer used to convert numbers
   char pbszBuffer[iSprintfBufferSize_g];

   const gd::variant_view::value& value = variantValue.m_V; // get union from variant value

   auto uType = variantValue.type_number();
   switch( uType )
   {
   case eTypeNumberUnknown: 
      memcpy( pbszBuffer, "NULL", sizeof "NULL");
      uSize = 4;
      break;
   case eTypeNumberBit:
   case eTypeNumberBool:
      *pbszBuffer = value.b != 0 ? '1' : '0';
      uSize = 1;
      break;
   case eTypeNumberInt8: 
   {
      auto p_ = gd::utf8::itoa( (int32_t)value.int8, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberUInt8: 
   {
      auto p_ = gd::utf8::utoa( (uint32_t)value.uint8, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberInt16: 
   {
      auto p_ = gd::utf8::itoa( (int32_t)value.int16, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberUInt16: 
   {
      auto p_ = gd::utf8::utoa( (uint32_t)value.uint16, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberInt32: 
   {
      auto p_ = gd::utf8::itoa( (int32_t)value.int32, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberUInt32: 
   {
      auto p_ = gd::utf8::utoa( (uint32_t)value.int32, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberInt64: 
   {
      auto p_ = gd::utf8::itoa( (int64_t)value.int64, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;                                       // calculate filled buffer size
   }
   break;
   case eTypeNumberUInt64: 
   {
      auto p_ = gd::utf8::utoa( (uint64_t)value.uint64, (uint8_t*)pbszBuffer );
      uSize = p_ - (uint8_t*)pbszBuffer;
   }
   break;
   case eTypeNumberFloat: 
   {
      uSize = ::sprintf( pbszBuffer, "%f", value.f );
   }
   break;
   case eTypeNumberDouble: 
   {
      uSize = ::sprintf( pbszBuffer, "%.17g", value.d );
   }
   break;
   case eTypeNumberGuid: 
   {
      append_binary( (uint8_t*)value.pb, 16, stringSql );
   }
   break;
   case eTypeNumberString: 
   {
      append_ascii( (uint8_t*)value.pb, variantValue.length(), stringSql );
   }
   break;
   case eTypeNumberUtf8String: 
   {
      append_utf8( (uint8_t*)value.pb, stringSql );
   }
   break;
   case eTypeNumberBinary: 
   {
      append_binary( (uint8_t*)value.pb, variantValue.length(), stringSql );
   }
   break;
      
/*
   case eTypeNumberWString     : return *m_V.pwsz != L'\0' ? true : false;
*/
   default:                                                                    assert( false );
   }

   if( uSize != 0 ) { stringSql.append( pbszBuffer, uSize ); };

}

/** -------------------------------------------------------------------------- append_g
 * @brief Append string_view value to string in a format that works for sql
 * 
 * Methods used to check type and append string to sql string
 * gd::types::is_binary_g( uType )
 * gd::types::is_number_g( uType )
 * gd::types::is_boolean_g( uType )
 * 
 * This function assumes stringValue is already in the correct text format.
 * It handles:
 * - Numbers (int, float, etc.) - appended as-is without quotes
 * - Booleans - appended as-is (should be '0' or '1') without quotes  
 * - Strings - wrapped in single quotes with internal quotes doubled
 * - Binary - formatted according to database-specific syntax
 * 
 * @param stringValue value to append (already in correct format)
 * @param uType type of the value (from gd::types)
 * @param uDialect SQL dialect to use for formatting
 * @param stringSql output string to append formatted value to
 */
void append_g( std::string_view stringValue, unsigned uType, unsigned uDialect, std::string& stringSql )
{
   using namespace gd::types;

#ifndef NDEBUG
   [[maybe_unused]] auto stringTypeName_d = type_name_g( uType ); // for debugging, what type is it
#endif // NDEBUG
   
   // Handle numbers and booleans - append directly without quotes
   // Numbers: integers, floats, decimals
   // Booleans: 0 or 1 (treated as numbers in SQL)
   if( is_number_g( uType ) || is_boolean_g( uType ) )
   {
      stringSql.append( stringValue.data(), stringValue.length() );  return;
   }
   
   // Handle binary types - different databases have different binary literal syntax
   // Binary data is typically represented as hexadecimal strings, but the exact syntax varies:
   if( is_binary_g( uType ) )
   {
      unsigned uLength = static_cast<unsigned>( stringValue.length() );                            assert( uLength % 2 == 0 ); // binary should be even length hex string
      
      switch( uDialect )
      {
      case eSqlDialectPostgreSql:
      case eSqlDialectCockroachDB:
      case eSqlDialectRedshift:
         // PostgreSQL family uses: E'\\x...' or '\\x...' format
         stringSql += "'\\\\x";
         stringSql.append(stringValue);
         stringSql += '\'';
         break;
         
      case eSqlDialectMySql:
      case eSqlDialectMariaDB:
         // MySQL/MariaDB uses: X'...' or 0x... format (X'...' is preferred)
         stringSql += "X'";
         stringSql.append(stringValue);
         stringSql += '\'';
         break;
         
      case eSqlDialectSqlServer:
         // SQL Server uses: 0x... format
         stringSql += "0x";
         stringSql.append(stringValue);
         break;
         
      case eSqlDialectOracle:
         // Oracle uses: HEXTORAW('...') format
         stringSql += "HEXTORAW('";
         stringSql.append(stringValue);
         stringSql += "')";
         break;
         
      case eSqlDialectSqlite:
         // SQLite uses: X'...' format
         stringSql += "X'";
         stringSql.append(stringValue);
         stringSql += '\'';
         break;
         
      case eSqlDialectDB2:
         // DB2 uses: BLOB(X'...') or BX'...' format
         stringSql += "BX'";
         stringSql.append(stringValue);
         stringSql += '\'';
         break;
         
      default:
         // Default to PostgreSQL-style for ANSI compliance and cloud warehouses
         stringSql += "'\\\\x";
         stringSql.append(stringValue);
         stringSql += '\'';
         break;
      }
      
      return;
   }
   
   // Handle string types - need to properly escape quotes
   // All SQL databases use single quotes for strings and escape single quotes by doubling them
   stringSql += '\'';
   
   // Fast path: scan for quotes to decide if we need special handling
   const char* piData = stringValue.data();
   const char* piEnd = piData + stringValue.length();
   const char* piStart = piData;
   
   // Scan and copy in chunks, doubling quotes as we find them
   while( piData < piEnd )
   {
      if( *piData == '\'' )
      {
         // Copy everything up to (but not including) the quote
         if( piData > piStart )
         {
            stringSql.append( piStart, piData - piStart );
         }
         // Add doubled quote
         stringSql += "''";
         piData++;
         piStart = piData; // Reset start to character after quote
      }
      else { piData++; }
   }
   
   // Copy any remaining characters
   if( piData > piStart ) { stringSql.append( piStart, piData - piStart ); }
   
   stringSql += '\'';
}

/**  -------------------------------------------------------------------------- append_g
 * @brief Append a `variant_view` value to a SQL string with optional type coercion and dialect handling.
 *
 * Dispatches appending logic based on whether an explicit `uType` override is provided.
 * - If `uType` is **0**, the variant's own type is used. Binary values are converted to a
 *   hex string before appending; all other types are appended directly.
 * - If `uType` is **non-zero**, the variant is treated as a string. A `std::string_view`
 *   is used when available, otherwise the variant is materialized to a `std::string` first.
 *
 * @param variantviewValue  The value to append, expressed as a non-owning variant view.
 * @param uType             Target SQL type override. Pass `0` to use the variant's intrinsic type.
 * @param uDialect          SQL dialect identifier that controls dialect-specific formatting.
 * @param stringSql         Output SQL string that the formatted value is appended to.
 * @param tag_view          Tag dispatch parameter selecting the `variant_view` overload.
 */
void append_g( gd::variant_view variantviewValue, unsigned uType, unsigned uDialect, std::string& stringSql, gd::types::tag_view )
{
   using namespace gd::types;
   if( uType == 0 )                                                           // Use variant type
   { 
      if( variantviewValue.is_binary() == true )
      {
         std::string stringBinary;
         const auto uLength = variantviewValue.length();
         gd::binary_to_hex_g( (const uint8_t*)variantviewValue.data(), uLength, stringBinary ); // Convert binary to hex string
         append_g( stringBinary, gd::types::type_g("binary"), uDialect, stringSql); // Delegate to raw append_g for binary data
      }
      else 
      {
         append_g( variantviewValue, stringSql );                             // Delegate to main append_g for non-binary data
      }
   }
   else 
   {                                                                          // Here we have type and that converts string to the correct format
      if( variantviewValue.is_string() )
      {
         append_g( variantviewValue.as_string_view(), uType, uDialect, stringSql ); // Delegate to main append_g for string data
      }
      else
      {
         std::string stringValue = variantviewValue.as_string();              // Convert variant to string
         append_g( stringValue, uType, uDialect, stringSql );                 // Delegate to main append_g for string data
      }
   }
}

/**  ---------------------------------------------------------------- append_identifier_g
 * @brief Append a dialect-quoted SQL identifier to `stringSql`
 * 
 * Wraps `stringColumn` using the identifier delimiter required by `uDialect`
 * and appends the result to `stringSql`.
 * 
 * Use this for SQL identifiers such as column names or table names when the
 * generated SQL must follow dialect-specific quoting rules.
 * 
 * @param stringColumn identifier text to append
 * @param uDialect SQL dialect selecting which identifier quote characters to use
 * @param stringSql destination SQL string that receives the quoted identifier
 * @return void Appends the formatted identifier to `stringSql`
 */
void append_identifier_g( std::string_view stringColumn, unsigned uDialect, std::string& stringSql )
{
   using namespace gd::types;

   auto escape_add_ = [&]( std::string_view stringIdentifier, char iQuoteCharacter )
   {
      const char* piData = stringIdentifier.data();
      const char* piStart = piData;
      const char* piEnd = piData + stringIdentifier.size();

      while( piData < piEnd )
      {
         if( *piData == iQuoteCharacter )
         {
            if( piData > piStart )
            {
               stringSql.append( piStart, piData - piStart );
            }

            stringSql += iQuoteCharacter;
            stringSql += iQuoteCharacter;
            piData++;
            piStart = piData;
         }
         else { piData++; }
      }

      if( piData > piStart ) { stringSql.append( piStart, piData - piStart ); }
   };

   // Handle identifiers (e.g., column names) - need to quote if they contain special characters or are reserved words
   // Different databases have different identifier quoting characters:
   switch( uDialect )
   {
   case eSqlDialectPostgreSql:
   case eSqlDialectCockroachDB:
   case eSqlDialectRedshift:
   // PostgreSQL family uses double quotes for identifiers
   stringSql += '"';
   escape_add_( stringColumn, '"' );
   stringSql += '"';
   break;

   case eSqlDialectMySql:
   case eSqlDialectMariaDB:
   // MySQL/MariaDB uses backticks for identifiers
   stringSql += '`';
   escape_add_( stringColumn, '`' );
   stringSql += '`';
   break;

   case eSqlDialectSqlServer:
   // SQL Server uses square brackets for identifiers
   stringSql += '[';
   escape_add_( stringColumn, ']' );
   stringSql += ']';
   break;

   case eSqlDialectOracle:
   // Oracle uses double quotes for identifiers
   stringSql += '"';
   escape_add_( stringColumn, '"' );
   stringSql += '"';
   break;

   case eSqlDialectSqlite:
   // SQLite allows both double quotes and backticks, but double quotes are more standard
   stringSql += '"';
   escape_add_( stringColumn, '"' );
   stringSql += '"';
   break;

   case eSqlDialectDB2:
   // DB2 uses double quotes for identifiers
   stringSql += '"';
   escape_add_( stringColumn, '"' );
   stringSql += '"';
   break;

   default:
   // Default to double quotes for ANSI compliance
   stringSql += '"';
   escape_add_( stringColumn, '"' );
   stringSql += '"';
   break;
   }
}


/** --------------------------------------------------------------------------- validate_value_g
 * @brief Validate that a string value is correctly formatted for a given type.
 *
 * This function checks if `stringValue` is a valid representation of the type specified by `uType`.
 * It performs basic validation based on the type category (number, boolean, binary, string).
 *
 * For numbers and booleans, it checks if the string contains only valid characters for those types.
 * For binary types, it checks if the string is a valid hex string of the expected length.
 * For strings, it assumes any value is valid since it will be properly escaped when appended.
 *
 * @param stringValue The string representation of the value to validate.
 * @param uType The type identifier from `gd::types` that specifies how to interpret `stringValue`.
 * @return `true` if `stringValue` is valid for the specified type; otherwise, `false`.
 */
bool validate_value_g( std::string_view stringValue, unsigned uType )
{
   using namespace gd::types;
   if( is_number_g( uType ) || is_boolean_g( uType ) )
   {
      auto uSize = gd::types::value_textsize_g( uType );                      // Get expected size if fixed type (guid)
      if( uSize > 0 && stringValue.length() > uSize ) { return false; }       // Check if string length is within expected max size 
      // For numbers and booleans, we can do a simple check to see if the string is a valid representation
      // This is a very basic check and can be improved with regex or more comprehensive parsing
      for( char c : stringValue )
      {
         if( !std::isdigit( c ) && c != '.' && c != '-' && c != '+' && c != 'e' && c != 'E' )
         {
            return false; // Invalid character for number
         }
      }
      return true; // Basic check passed, assume it's valid
   }
   else if( is_binary_g( uType ) )
   {
      // For binary data, we expect a hex string (even length, only hex characters)
      if( stringValue.length() % 2 != 0 ) { return false; }                   // Hex string must have even length

      auto uSize = gd::types::value_textsize_g( uType );                      // Get expected size if fixed type (guid)
      if( uSize > 0 && stringValue.length() > uSize ) { return false; }       // Check if hex string length matches expected size

      for( char c : stringValue )
      {
         if( !std::isxdigit( c ) )
         {
            return false; // Invalid character for hex string
         }
      }
      return true; // Valid hex string
   }
   else
   {
      // For strings, we can allow any value since it will be properly escaped when appended
      return true;
   }
}



/** --------------------------------------------------------------------------- make_bulk_g
 * @brief Prepare two sql queries used for doing some sort of database bulk operation
 * 
 * Why two queries?
 * Doing inserts you often have two parts, one fixed and one that is repeated for each row, for example:
 * @verbatim
 * INSERT INTO table_name (column1, column2) VALUES
 * and then the part that is repeated for each row:
 * (value1, value2), (value1, value2), (value1, value2)
 * @endverbatim
 * 
 * @param stringFixed fixed string part that is only added once
 * @param stringParameter parameter part is the part that is copied bulk count times
 * @param uCount total number of rows to execute
 * @param uBulkCount max number of rows in each bulk command
 * @return std::tuple<uint64_t, std::string, std::string> tuple with number of full bulk strings needed
           to bulk all data and then the full bulk string, also rest bulk to execute tail rows
*/
std::tuple<uint64_t, std::string, std::string> make_bulk_g( const std::string_view& stringFixed, const std::string_view& stringParameter, uint64_t uCount, uint64_t uBulkCount )
{
   // ## local method used to append repeated string count number of times.
   auto repeat_ = []( const std::string_view& stringAppend, uint64_t uCount, std::string& stringSql ) -> void {  assert( uCount > 0 );
      stringSql.reserve( stringSql.length() + uCount * stringAppend.length() );// allocate needed space in string to avoid relocation
      stringSql += stringAppend;                                               // add first row
      if( uCount == 1 ) return;                                                // only one row, no need to add more with comma separation

      // ## append rest, generate string with comma to avoid multiple copy
      std::string stringAppendWitComma{ ',' };
      stringAppendWitComma += stringAppend;
      while( --uCount > 0 ) { stringSql += stringAppendWitComma; }
   };

   std::string stringSqlFull;
   std::string strinSqlRest;

   uint64_t uSectionCount = uCount / uBulkCount;                               // Number of bulk sections with max bulk count
   uint64_t uTailCount = uCount % uBulkCount;                                  // Tail rows
   uint64_t uActiveRow = 0;                                                    // Row index for row value in table that is processed

   if( uSectionCount > 0 )
   {
      stringSqlFull = stringFixed;                                             // fixed part
      repeat_( stringParameter, uBulkCount, stringSqlFull );                   // build sql to bulk max amount of rows
   }

   if( uTailCount > 0 )
   {
      strinSqlRest = stringFixed;                                              // fixed part
      repeat_( stringParameter, uTailCount, strinSqlRest );                    // build sql to bulk tail amount of rows
   }

   return { uSectionCount, std::move(stringSqlFull), std::move(strinSqlRest) };
}

namespace {
   /** ---------------------------------------------------------------------------
    * @brief Parse placeholder and extract name and format specifier
    * @param stringPlaceholder full placeholder text (e.g., "value:%.2f")
    * @param stringName output parameter for variable name
    * @param stringFormat output parameter for format specification
   */
   void get_placeholder( const std::string_view& stringPlaceholder, std::string& stringName, std::string& stringFormat )
   {
      stringName.clear();
      stringFormat.clear();
   
      // ## Find colon separator between name and format and replace

      auto uColonPosition = stringPlaceholder.find(':');
      
      if( uColonPosition == std::string_view::npos ) { stringName = stringPlaceholder; } // no format specifier
      else
      {
         stringName = stringPlaceholder.substr(0, uColonPosition);
         stringFormat = stringPlaceholder.substr(uColonPosition + 1);
      }
   }   
}

// @brief Replace placeholders in a string with values @see replace_g
template <typename ARGUMENTS> 
std::pair<bool,std::string> replace_implementation(const std::string_view& stringSource, const ARGUMENTS& argumentsValue, std::string& stringNew, tag_brace)
{
   using namespace gd::types;

   unsigned uArgumentIndex = 0;
   std::string stringName;       // current variable name that is replaced

   for(auto it = std::begin( stringSource ), itEnd = std::end( stringSource ); it != itEnd; it++ )
   {
      if(*it != '{')
      {
         if(*it != '\'' ) stringNew += *it;                                    // no quote then copy character
         else
         {                                                                     // string is found, when in string we need to copy until end of string is found
            const char* piFind = &(*it) + 1; 

            // ## Check for double qoute, same as single .....................
            if( *piFind == '\'' )                                             // '' - double quote, copy one and continue
            {
               stringNew += *it;
               it++;
               continue;
            }

            piFind = gd::parse::strchr( piFind, '\'', gd::parse::sql{} );  // method used to find last quote, this method knows how to skip double quoutes
            if(piFind != nullptr && piFind <= &(*(itEnd - 1)))
            {
               auto uSize = (piFind - &(*it));
               stringNew.append( &(*it), uSize + 1);                           // append text including first quote (note + 1)
               it += uSize;                                                    // move iterator to end of string
            }
            else
            {
               auto uSizeToEnd = std::distance(it, itEnd);                     // get distance to end of string
               if( uSizeToEnd > 20 ) uSizeToEnd = 20;                          // limit to 20 characters
               const auto* piPosition = &( *it );
               return { false, std::string("no quote ending: ") + std::string( piPosition, uSizeToEnd) }; // end of string not found, return text and the first 20 characters
            }
         }
      }
      else
      {
         bool bRequired = false;                                               // mark if value is required
         it++;
         if( *it == '*' ) { bRequired = true; it++; }                          // check if value is required

         // ## copy name of variable .........................................
         stringName.clear();
         while(*it != '}' && it != itEnd) { stringName += *it; it++; }

         if(*it == '}')
         {
            bool bRaw = false; // mark if value is added raw without sql escaping
            gd::variant_view variantviewInsert; // value to insert

            if(stringName.empty() == false)
            {
               char chFirst = stringName.at( 0 );                              // get first character
               if(chFirst == '=')
               {
                  bRaw = true;
                  stringName.erase( stringName.begin() );                      // remove equal character
               }
            }

            if(stringName.empty() == true)
            {
               variantviewInsert = argumentsValue[uArgumentIndex].as_variant_view();
               uArgumentIndex++;
            }
            else
            {
               // ### investigate type of name
               char iFirst = stringName.at( 0 );                              // get first character

               if( is_ctype_g( iFirst, "digit"_ctype ) == true)               // is value a number
               {
                  unsigned uIndex = std::stoul( stringName );                                      assert( uIndex < 0xffff ); //realistic ??
                  variantviewInsert = argumentsValue[uIndex].as_variant_view();
               }
               else { variantviewInsert = argumentsValue[stringName].as_variant_view(); }
            }

            // ## check if value is required and if value is found return error
            if( bRequired == true && variantviewInsert.is_null() == true )
            {
               return { false, std::string("required value not found: ") + stringName };
            }

            if( bRaw == false ) append_g( variantviewInsert, stringNew );                     // add value to work in sql
            else                append_g( variantviewInsert, stringNew, gd::sql::tag_raw{});  // add value to string without fix for quotes if needed for value
         }// if(*it == '}') {
      }
   }// for(auto it = std::begin( stringSource ...

   return { true, std::string{} };
}

/** ---------------------------------------------------------------------------
 * @brief Replaces placeholders in a source string with values from an argument list, producing a new string.
 *
 * This function processes a source string, replacing placeholders (denoted by curly braces `{}`) with corresponding
 * values from the provided `argumentsValue`. Placeholders can reference arguments by index (e.g., `{0}`) or name
 * (e.g., `{name}`). Special syntax like `{*name}` indicates a required value, and `{=name}` indicates raw value
 * insertion without SQL-specific escaping. The resulting string is built in `stringNew`. The function handles
 * quoted strings and skips them appropriately.
 * 
 * Note that double '' is replaced with single ' and works as a normal character
 *
 * @param stringSource The input string containing placeholders to be replaced (as a string_view).
 * @param argumentsValue The collection of arguments providing values for placeholder substitution.
 * @param[out] stringNew The output string where the result is constructed.
 * @param tag_brace A tag indicating this function processes brace-style placeholders (implementation-specific).
 *
 * @return A pair containing:
 *         - `bool`: `true` if the replacement succeeded, `false` if an error occurred (e.g., missing required value or unclosed quote).
 *         - `std::string`: An error message if the operation failed; empty if successful.
 *
 * @note The function assumes the input string is well-formed except where errors are explicitly checked (e.g., unclosed quotes).
 * @note If a placeholder starts with '=', the value is appended raw without SQL escaping.
 * @note The function modifies `stringNew` incrementally and clears it only implicitly via assignment.
 * 
 * @par Examples
 * @parblock
 * **Example 1: Basic indexed placeholder replacement**  
 * @code
 * gd::argument::arguments args({"Alice", 42});
 * std::string result;
 * auto [success, error] = replace_g("Hello {0}, age {1}", args, result, tag_brace{});
 * // success = true, result = "Hello Alice, age 42", error = ""
 * @endcode
 *
 * **Example 2: Named placeholders with SQL escaping**  
 * @code
 * gd::argument::arguments args({{"name", "O'Reilly"}, {"id", 123}});
 * std::string result;
 * auto [success, error] = replace_g("WHERE name = '{name}' AND id = {id}", args, result, tag_brace{});
 * // success = true, result = "WHERE name = 'O''Reilly' AND id = 123", error = ""
 * @endcode
 *
 * **Example 3: Required value with missing argument**  
 * @code
 * gd::argument::arguments args({{"id", 123}});
 * std::string result;
 * auto [success, error] = replace_g("WHERE name = {*name}", args, result, tag_brace{});
 * // success = false, result unchanged, error = "required value not found: name"
 * @endcode
 *
 * **Example 4: Raw value insertion**  
 * @code
 * gd::argument::arguments args({{"table", "users"}});
 * std::string result;
 * auto [success, error] = replace_g("SELECT * FROM {=table}", args, result, tag_brace{});
 * // success = true, result = "SELECT * FROM users", error = ""
 * @endcode
 *
 * **Example 5: Unclosed quote error**  
 * @code
 * gd::argument::arguments args;
 * std::string result;
 * auto [success, error] = replace_g("WHERE name = 'test", args, result, tag_brace{});
 * // success = false, result unchanged, error = "no quote ending: 'test"
 * @endcode
 * @endparblock
 */
std::pair<bool,std::string> replace_g(const std::string_view& stringSource, const gd::argument::arguments& argumentsValue, std::string& stringNew, tag_brace)
{
   return replace_implementation(stringSource, argumentsValue, stringNew, tag_brace{});
}

/// @brief Replace placeholders in a string with values @see replace_g
std::pair<bool,std::string> replace_g( const std::string_view& stringSource, const gd::argument::shared::arguments& argumentsValue, std::string& stringNew, tag_brace )
{
   return replace_implementation(stringSource, argumentsValue, stringNew, tag_brace{});
}

/** --------------------------------------------------------------------------- format `replace_g`
 * @brief replace value with sql formating, if argument to replace is not found then old replacement identifier is kept
 * @code
std::string stringTemplate = "...{=one}...{=one1}...{=one}...{=one}..";
auto string1 = gd::sql::replace_g( stringTemplate, {{"one1","111"}}, gd::sql::tag_brace{}, gd::sql::tag_keep_not_found{} );
REQUIRE( string1 == "...{=one}...111...{=one}...{=one}.." );
 * @endcode
 * @param stringSource string with values to replace
 * @param argumentsValue arguments that holds values to replace with
 * @return  std::string string with replaced values
 */
std::string replace_g(const std::string_view& stringSource, const gd::argument::arguments& argumentsValue, tag_brace, tag_keep_not_found )
{
   using namespace gd::types;

   unsigned uArgumentIndex = 0;
   std::string stringName;       // current variable name that is replaced
   std::string stringNew;        // new created string

   for(auto it = std::begin( stringSource ), itEnd = std::end( stringSource ); it != itEnd; it++ )
   {
      if(*it != '{')
      {
         if(*it != '\'' ) stringNew += *it;                                    // no quote then copy character
         else
         {                                                                     // string is found, when in string we need to copy until end of string is found
            const char* piFind = &(*it) + 1; 
            piFind = gd::parse::strchr( piFind, '\'', gd::parse::sql{} );  // method used to find last quote, this method knows how to skip double quoutes
            if(piFind != nullptr && piFind <= &(*(itEnd - 1)))
            {
               auto uSize = (piFind - &(*it));
               stringNew.append( &(*it), uSize + 1);                           // append text including first quote (note + 1)
               it += uSize;
            }
            else
            {
               return stringNew;                                               // end of string not found, return text
            }
         }
      }
      else
      {
         const char* piFromKeep = &(*it);                                    // keep start position if name for template argument isnt found and therefore kept
         stringName.clear();
         it++;
         while(*it != '}' && it != itEnd)
         {
            stringName += *it;
            it++;
         }

         // store old part if no replace value is found for name, then this should be kept
         std::string_view stringKeepOld( piFromKeep, stringName.length() + 2 ); // 2 = sizeof("{}") - zero terminator

         if(*it == '}')
         {
            bool bRaw = false;
            gd::variant_view v_;

            if(stringName.empty() == false)
            {
               char chFirst = stringName.at( 0 );                              // get first character
               if(chFirst == '=')
               {
                  bRaw = true;
                  stringName.erase( stringName.begin() );                      // remove equal charact
               }
            }

            if(stringName.empty() == true)
            {
               v_ = argumentsValue[uArgumentIndex].as_variant_view();
               uArgumentIndex++;
            }
            else
            {
               // ## investigate type of name
               char chFirst = stringName.at( 0 );                              // get first character


               if( is_ctype_g( chFirst, "digit"_ctype ) == true)               // is value a number
               {
                  unsigned uIndex = std::stoul( stringName );                                   assert( uIndex < 0xffff ); //realistic ??
                  v_ = argumentsValue[uIndex].as_variant_view();
               }
               else
               {
                  v_ = argumentsValue[stringName].as_variant_view();
               }
            }

            if( v_.is_null() == false )
            {
               if( bRaw == false ) append_g( v_, stringNew );                  // add value to work in sql
               else                append_g( v_, stringNew, gd::sql::tag_raw{});// add value to string without fix for quotes if needed for value
            }
            else
            {
               stringNew += stringKeepOld;
            }
         }// if(*it == '}') {
      }
   }// for(auto it = std::begin( stringSource ...

   return stringNew;
}


 /** --------------------------------------------------------------------------
 * @brief Processes a string with SQL-style conditional replacement expressions.
 * 
 * This function parses and replaces templated expressions in the input string with values determined by a provided callback.
 * The expressions follow the format `{?name,true_value,false_value}`, where:
 * - `name` is evaluated via the `find_` callback to determine a boolean condition.
 * - `true_value` is inserted if the condition is true.
 * - `false_value` (optional) is inserted if the condition is false.
 * 
 * The function handles SQL string literals (single-quoted text) by preserving them, including proper handling of escaped quotes.
 * Non-expression text is copied as-is, except for single quotes, which trigger string literal parsing.
 * 
 * @param stringSource The input string containing text and optional replacement expressions.
 * @param find_ A callback function that takes a `std::string_view` (the `name` in the expression) and returns a `gd::variant_view` 
 *              indicating the condition's truth value.
 * @param pbError Pointer to a boolean flag (optional). Set to `true` if a parsing error occurs; `false` otherwise. If `nullptr`, errors are silently ignored.
 * @param tag_preprocess .
 * @return A new `std::string` with all expressions replaced according to the `find_` callback results.
 * 
 * @example
 * Input: "SELECT * FROM users WHERE active = {?status,1,0}"
 * If find_("status") returns true: "SELECT * FROM users WHERE active = 1"
 * If find_("status") returns false: "SELECT * FROM users WHERE active = 0"
 * 
 * @example
 * Input: "SELECT * FROM users WHERE active = {??custom_expression??}"
 * The entire text "custom_expression" is passed verbatim to find_(), and whatever
 * variant_view it returns is appended to the output.
 * 
 * Syntax summary:
 *   {?name;true_val;false_val}   — conditional replacement (existing behaviour)
 *   {??text here??}              — custom replacement: full text passed to find_()
 * 
 */
std::string replace_g(const std::string_view& stringSource, std::function<gd::variant_view (const std::string_view&)> find_, std::function<std::string (std::string_view, bool*)> expression_, bool* pbError, tag_preprocess )
{
   using namespace gd::types;
 
   unsigned uArgumentIndex = 0;
   std::string stringName;       // current variable name that is replaced
   std::string stringNew;        // new created string
   std::string_view stringExpression; // current variable name that is replaced
 
   stringNew.reserve( stringSource.length() );                               // pre allocate
 
   if( pbError != nullptr ) *pbError = false;
 
   for( const char* pit = stringSource.data(), * pitEnd = stringSource.data() + stringSource.length(); pit < pitEnd; pit++ )
   {
      if(*pit != iBeginBrace_g || (*pit == iBeginBrace_g && *(pit + 1) != iQuestion_g) )
      {
         if(*pit != '\'' ) stringNew += *pit;                                  // no quote then copy character
         else
         {                                                                     // string is found, when in string we need to copy until end of string is found
            const char* piFind = pit + 1; 
            piFind = gd::parse::strchr( piFind, '\'', gd::parse::sql{} );  // method used to find last quote, this method knows how to skip double quoutes
            if( piFind != nullptr && piFind <= pitEnd )
            {
               auto uSize = (piFind - pit);
               stringNew.append( pit, uSize + 1);                              // append text including first quote (note + 1)
               pit += uSize;
            }
            else
            {
               return stringNew;                                               // end of string not found, return text
            }
         }
      }
      else
      {
         pit += 2;                                                            // move past "{?"
 
         // ## check for custom replacement block: {?? text here ??}
         // A second '?' immediately after "{?" triggers the custom path.
         if( pit < pitEnd && *pit == iQuestion_g )                            // check for second '?' "{??", if found then this is custom replacement block
         {
            pit++;                                                            // move past the second '?', now pointing at content start
 
            const char* piBegin = pit;
 
            // ### scan forward for the closing sequence "??}"
            const char* piClose = nullptr; // close position of custom block
            for( const char* pi_ = piBegin; pi_ + 2 < pitEnd; pi_++ )
            {
               if( pi_[0] == iQuestion_g && pi_[1] == iQuestion_g && pi_[2] == iEndBrace_g ) { piClose = pi_; break; } // found closing "??}"
            }
 
            if( piClose == nullptr )                                         // If null, closing "??}" was not found, this is a malformed custom block.
            {                                                                // Missing closing "??}" for custom block
               if( pbError != nullptr ) *pbError = true;                     // malformed: closing "??}" not found
               return std::string();
            }
 
            // ### pass the entire inner text to the callback and append the result
            std::string_view stringCustom( piBegin, piClose - piBegin ); // content between "??" and "??}"
            std::string stringResult = expression_( stringCustom, pbError );  // call expression callback with content
            if( pbError != nullptr && *pbError == true ) return std::string(); // if error occurred in expression callback, return empty string
            stringNew += stringResult;                                        // append returned string as-is
 
            pit = piClose + 2;                                                // advance past "??}" — loop's pit++ will step over '}'
            continue;
         }
 
         // ## existing conditional replacement block: {?name;true_val;false_val}
         stringExpression = std::string_view();
 
         const char* piBegin = pit;
         const char* piEnd = gd::parse::strchr( piBegin, stringSource.data() + stringSource.length(), '}', '{', gd::parse::tag_scope{});
 
         // ## parse first part to found out what to do, sample format is: {?name;true_value;false_value}
         const char* piSemicolon = gd::parse::strchr( piBegin, piEnd, iSemicolon_g ); // find first semicolon, this is separator between name and true/false values
         if(*piSemicolon != iSemicolon_g)
         {
            if( pbError != nullptr ) *pbError = true;
            return std::string();
         }
 
         // ## check name or expression
         stringExpression = std::string_view( piBegin, piSemicolon - piBegin );
         gd::variant_view value_ = find_(stringExpression);
         bool bTrue = true;
         if( value_.empty() == true ) bTrue = false;
         else { bTrue = value_.is_true(); }
 
         //bool bTrue = find_(stringExpression).is_null() == false ? true : false;
 
         // ### extract rest
         piBegin = piSemicolon + 1;
         stringExpression = std::string_view( piBegin, piEnd - piBegin );
         std::vector<std::string_view> vectorPart;
         gd::utf8::split( stringExpression, iSemicolon_g, vectorPart );
 
         if(vectorPart.empty() == false)
         {
            if(bTrue == true)
            {
               stringNew.append( vectorPart[0] );
            }
            else if(vectorPart.size() > 1)
            {
               stringNew.append( vectorPart[1] );
            }
         }
 
         pit = piEnd;
      }
   }// for(auto it = std::begin( stringSource ...
 
   return stringNew;
}


_GD_SQL_QUERY_END
