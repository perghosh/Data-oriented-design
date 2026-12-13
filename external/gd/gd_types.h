// @FILE [tag: gd, types, constants] [description: Core constants for gd type system] [type: header] [name: gd_types.h]

/**
 * \file gd_types.h
 * 
 * \brief Core constants for gd type system
 * 
 * gd code is based on a type system where each primitive type has a number. This
 * type system is vital for all gd code and with that type system different logic
 * within gd is able to communicate without knowing about code in different parts.
 * 
 * # Overview
 * 
 * | Section                | Description                                                                 |
 * |------------------------|-----------------------------------------------------------------------------|
 * | Tag Dispatchers        | Zero-cost structs for command, type, state, value, STL, format, unit, etc.  |
 * | Type Numbers           | `enumTypeNumber` - Unique numbers for primitive and derived types.           |
 * | Type Groups            | `enumTypeGroup` - Bitmask flags for type categories (number, string, etc).  |
 * | Type Details           | `enumTypeDetail` - Additional type flags (e.g., reference).                 |
 * | Combined Type Info     | `enumType` - Combines number, group, size, and detail for each type.        |
 * | Type Helpers           | Functions to extract type number/group/size, check type properties.         |
 * | Character Types/Groups | Constants and helpers for character classification and fast lookup.         |
 * | Type Name/Conversion   | Functions to convert between type names and type numbers.                   |
 * | Alignment              | `enumAlign` and helpers for text alignment based on type.                   |
 * | STL Type Traits        | Templates to detect std::list, std::vector, std::variant, etc.              |
 * 
 */



#pragma once

#include <cassert>
#include <cstring>
#include <limits>
#include <list>
#include <span>
#include <type_traits>
#include <stdint.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#ifndef _GD_TYPES
#define _GD_TYPES
#endif

// @AI [tag: gd, type, constants] [llm: core]

#ifndef _GD_TYPES_BEGIN
#define _GD_TYPES_BEGIN namespace gd { namespace types {
#define _GD_TYPES_END } }
#endif

_GD_TYPES_BEGIN


#if defined( __clang__ )
   #pragma GCC diagnostic push
   #pragma clang diagnostic ignored "-Wdeprecated-enum-enum-conversion"
#elif defined( __GNUC__ )
   #pragma GCC diagnostic push
   #pragma GCC diagnostic ignored "-Wdeprecated-enum-enum-conversion"
#elif defined( _MSC_VER )
   #pragma warning(push)
   #pragma warning( disable : 26495 26812 4063 4100 4189 4244 4389 4456 4457 4702 5054 )
#endif

#define GD_TYPES_VERSION 0x00000001 ///< version number for gd types

/*
 * tag dispatchers used in gd code
 * tag dispatchers have zero cost and removes the need to create a lot of different names for methods
 */


// ----------------------------------------------------------------------------
// ## command related tag dispatchers
struct tag_command_add {};      ///< add command, like add item to list
struct tag_command_remove {};   ///< remove command, like remove item from list
struct tag_command_update {};   ///< update command, like update item in list
struct tag_command_generate {}; ///< generate command, like generate new item or data
struct tag_command_execute {};  ///< execute command, like run a function or method
struct tag_command_random {};   ///< random command, like generate random value or item
struct tag_command_sort {};     ///< sort command, like sort items in a list or array
struct tag_command_filter {};   ///< filter command, like filter items in a list or array
struct tag_command_nullify {};  ///< nullify command, like set item to null or empty state


// ----------------------------------------------------------------------------
// ## type related tag dispatchers
struct tag_type_unsigned {};  ///< unsigned type, like uint8_t, uint16_t, uint32_t, uint64_t
struct tag_type_signed {};    ///< signed type, like int8_t, int16_t, int32_t, int64_t
struct tag_type_decimal {};   ///< number with decimals, like float or double
struct tag_type_integer {};   ///< integer type, like int or long
struct tag_type_number {};    ///< any number type, like int, float, double, etc

// ----------------------------------------------------------------------------
// ## state related tag dispatchers
struct tag_state_active {};   ///< active state, like currently operational
struct tag_state_canceled {}; ///< canceled state, like aborted or nullified
struct tag_state_completed {};///< completed state, like finished or done
struct tag_state_error {};    ///< error state, like an error occurred
struct tag_state_failure {};  ///< failure state
struct tag_state_inactive {}; ///< inactive state, like paused or disabled
struct tag_state_pending {};  ///< pending state, like awaiting processing
struct tag_state_queued {};   ///< queued state, like waiting in a queue
struct tag_state_running {};  ///< running state, like in progress
struct tag_state_stopped {};  ///< stopped state, like halted or terminated
struct tag_state_success {};  ///< success state

// ----------------------------------------------------------------------------
// ## focus on count
struct tag_count {};          ///< count is used in some form
struct tag_single {};         ///< single is used in some form
struct tag_double {};         ///< double is used in some form
struct tag_multiple {};       ///< multiple is used in some form
struct tag_null {};           ///< null is used in some form
struct tag_not_null {};       ///< not null is used in some form
struct tag_min {};            ///< min is used in some form
struct tag_max {};            ///< max is used in some form


// ----------------------------------------------------------------------------
// ## value related tag dispatchers

struct tag_alias {};          ///< alias is used in some form
struct tag_background {};     ///< background color used in some form
struct tag_card {};           ///< card is used in some form, like a data card or card form
struct tag_category {};       ///< category is used in some form, like type or group
struct tag_class {};          ///< class is used in some form, like a class name or classification
struct tag_code {};           ///< code is used in some form, like a reference code
struct tag_color {};          ///< color used in some form
struct tag_column {};         ///< column is used in some form, like table columns
struct tag_command {};        ///< command is used in some form, like a short command value
struct tag_comment {};        ///< comment is used in some form, like user notes
struct tag_date {};           ///< date is used in some form
struct tag_description {};    ///< description is used in some form
struct tag_dimension {};      ///< dimension is used in some form, like width/height
struct tag_duration {};       ///< duration is used in some form, like time duration
struct tag_error {};          ///< error is used in some form
struct tag_field {};          ///< field is used in some form, like table fields
struct tag_flag {};           ///< flag is used in some form, like true/false or on/off
struct tag_id {};             ///< id is used in some form
struct tag_index {};          ///< index is used in some form, like a numeric position
struct tag_key {};            ///< key is used in some form
struct tag_label {};          ///< label is used in some form, like a short identifier
struct tag_measurement {};    ///< measure is used in some form, like a measurement value
struct tag_message {};        ///< message is used in some form, like a text message
struct tag_metadata {};       ///< metadata is used in some form, like additional info
struct tag_name {};           ///< name is used in some form
struct tag_priority {};       ///< priority is used in some form, like high/low
struct tag_reference {};      ///< reference is used in some form, like a pointer or link
struct tag_role {};           ///< role is used in some form, like user role or permission
struct tag_same {};           ///< same (type, value or something else) is used in some form, like matching types
struct tag_state {};          ///< state is used in some form, like current condition
struct tag_status {};         ///< status is used in some form, like active/inactive
struct tag_success {};        ///< success is used in some form
struct tag_table {};          ///< table is used in some form
struct tag_tag {};            ///< tag value
struct tag_temporary {};      ///< temporary is used in some form, like a temporary value or state
struct tag_timestamp {};      ///< timestamp is used in some form, like a date-time combination
struct tag_type {};           ///< type is used in some form, like data type or class
struct tag_value {};          ///< value used in some form
struct tag_version {};        ///< version is used in some form, like v1.0
struct tag_warning {};        ///< warning is used in some form

struct tag_main_type {};      ///< main type if there are secondary types
struct tag_secondary_type {}; ///< secondary type if there are main types

struct tag_buffer {};         ///< buffer is used in some form, like a memory buffer
struct tag_callback {};       ///< callback is used in some form, like a function pointer
struct tag_constant {};       ///< constant is used in some form, like a fixed value
struct tag_method {};         ///< method is used in some form
struct tag_object {};         ///< object is used in some form, like an instance
struct tag_parameter {};      ///< parameter is used in some form, like a function argument
struct tag_pointer {};        ///< pointer is used in some form, like a memory address
struct tag_property {};       ///< property is used in some form
struct tag_variable {};       ///< variable is used in some form

// ----------------------------------------------------------------------------
// ## focus on action

struct tag_try {};            ///< try is used in some form, like a try-catch block
struct tag_force {};          ///< force is used in some form, like force a value or state
struct tag_default {};        ///< default is used in some form, like a default value or state
struct tag_custom {};         ///< custom is used in some form, like a user-defined value or state
struct tag_special {};        ///< special is used in some form, like a special value or state
struct tag_safe {};           ///< safe is used in some form, like safe operation or value
struct tag_unsafe {};         ///< unsafe is used in some form, like unsafe operation or value

// ----------------------------------------------------------------------------
// ## stl tag dispatchers, used to glue with stl

struct tag_list {};           ///< stl std::list object is used in some form
struct tag_map {};            ///< stl std::map object is used in some form
struct tag_optional {};       ///< stl std::optional object is used in some form
struct tag_pair {};           ///< stl std::pair object is used in some form
struct tag_queue {};          ///< stl std::queue object is used in some form
struct tag_set {};            ///< stl std::set object is used in some form
struct tag_stack {};          ///< stl std::stack object is used in some form
struct tag_string {};         ///< stl std::string object is used in some form
struct tag_string_view {};    ///< stl std::string_view object is used in some form
struct tag_tuple {};          ///< stl std::tuple object is used in some form
struct tag_variant {};        ///< stl std::variant object is used in some form
struct tag_vector {};         ///< stl std::vector object is used in some form

struct tag_recursive {};      ///< stl std::recursive object is used in some form

// ----------------------------------------------------------------------------
// ## format related tag dispatchers
struct tag_ascii {};          ///< data is in ascii format
struct tag_base32 {};         ///< data is in base32 format
struct tag_base64 {};         ///< data is in base64 format
struct tag_binary {};         ///< data is in binary format
struct tag_csv {};            ///< data is in csv format
struct tag_hex {};            ///< data is in hex format
struct tag_json {};           ///< data is in json format
struct tag_path {};           ///< data is in path format
struct tag_text {};           ///< data is in text format
struct tag_querystring {};    ///< data is in query string format, like `?key=value&key2=value2`  
struct tag_uri {};            ///< data is in uri format (url encoded)
struct tag_url {};            ///< data is in url format
struct tag_utf8 {};           ///< data is in utf8 format
struct tag_xml {};            ///< data is in xml format
struct tag_yaml {};           ///< data is in YAML format

// ----------------------------------------------------------------------------
// ## extended types
struct tag_uuid {};           ///< data is uuid

// ----------------------------------------------------------------------------
// ## unit related tag dispatchers
struct tag_angle {};          ///< data is in angle format, like 10.00 deg or 10.00 rad
struct tag_area {};           ///< data is in area format, like 10.00 m² or 10.00 ft²
struct tag_currency{};        ///< data is in currency format, like 10.00 EUR or 10.00 USD
struct tag_energy {};         ///< data is in energy format, like 10.00 J or 10.00 kWh
struct tag_frequency {};      ///< data is in frequency format, like 10.00 Hz or 10.00 kHz
struct tag_length{};          ///< data is in length format, like 10.00 m or 10.00 ft
struct tag_mass {};           ///< data is in mass format, like 10.00 g or 10.00 kg (alternative to weight)
struct tag_percent {};        ///< data is in percent format, like 10% or 0.1
struct tag_power {};          ///< data is in power format, like 10.00 W or 10.00 hp
struct tag_pressure {};       ///< data is in pressure format, like 10.00 Pa or 10.00 psi
struct tag_size {};           ///< data is in size format, like 10.00 MB or 10.00 GB
struct tag_speed {};          ///< data is in speed format, like 10.00 km/h or 10.00 mph
struct tag_temperature {};    ///< data is in temperature format, like 10.00 C or 10.00 F
struct tag_time {};           ///< data is in time format, like 10.00 s or 10.00 min
struct tag_volume {};         ///< data is in volume format, like 10.00 L or 10.00 gal
struct tag_weight {};         ///< data is in weight format, like 10.00 kg or 10.00 lb

// ----------------------------------------------------------------------------
// ## layout related tag dispatchers
struct tag_row_column {};     ///< row-column format, like Excel (rows horizontal, columns vertical)
struct tag_column_row {};     ///< column-row format, transposed Excel-like layout
struct tag_xy {};             ///< x-y ordering, like Cartesian coordinates (x horizontal, y vertical)
struct tag_yx {};             ///< y-x ordering, transposed Cartesian coordinates

// ----------------------------------------------------------------------------
// ## size related tag dispatchers
struct tag_size8 {};          ///< 8 bit value or some form of 8 bit size, like uint8_t or int8_t
struct tag_size16 {};         ///< 16 bit value or some form of 16 bit size
struct tag_size32 {};         ///< 32 bit value or some form of 32 bit size
struct tag_size64 {};         ///< 64 bit value or some form of 64 bit size 
struct tag_size128 {};        ///< 128 bit value or some form of 128 bit size 


// ----------------------------------------------------------------------------
// ## storage related tag dispatchers
struct tag_storage_memory {};  ///< memory storage, like RAM
struct tag_storage_disk {};    ///< disk storage, like HDD or SSD
struct tag_storage_cloud {};   ///< cloud storage, like AWS S3 or Azure Blob
struct tag_storage_cache {};   ///< cache storage, like in-memory cache or disk cache
struct tag_storage_temporary {};///< temporary storage, like temp files or in-memory temp data
struct tag_storage_permanent {};///< permanent storage, like database or long-term files
struct tag_storage_database {};///< database storage, like SQL or NoSQL databases




// ----------------------------------------------------------------------------
// ## operation related tag dispatchers
struct tag_canonical {};      ///< canonical is used in some form, like canonical form or canonical representation
struct tag_filter {};         ///< filter is used in some form, like filtering data
struct tag_raw {};            ///< do not perform any smart operations, just raw data
struct tag_strip {};          ///< strip is used in some form, like stripping whitespace or characters


// ----------------------------------------------------------------------------
// ## C++ related tag dispatchers, type of c++ development logic

/// tag dispatcher used to adjust data for the specific situation, data may be changed
struct tag_adjust {};

/// methods used to ask compiler for information
struct tag_ask_compiler {};

/// tag dispatcher to borrow memory from external container
struct tag_borrow {};

/// tag dispatcher used to avoid default implicit construction
struct tag_construct {};

/// member is used in some form, like class member variable or function
struct tag_member {};   

/// tag dispatcher used to create objects, like creating a new object, allocate etc
struct tag_create {}; 

/// tag dispatcher used to convert data from one type to another
struct tag_convert {}; 

/// tag dispatcher used to detect type of data, like detecting if data is integer, decimal or text or parsing format of data
struct tag_parse {}; 

/// tag dispatcher used to copy data from one type to another 
struct tag_copy {}; 

/// tag dispatcher used to copy data from one type to another, only primary members. for facades and other objects the "children" members are not copied
struct tag_copy_shallow {};

/// methods used for some sort of debug related logic
struct tag_debug {};

/// methods used for some validation related logic, like validating data or state
struct tag_validate {};

/// methods used to detect something, like detecting type or state
struct tag_detect {}; 

/// methods that are optimized for speed, like when there are multiple versions
struct tag_optimize {};

/// for internal use only
struct tag_internal {};

/// operations using owner objects, objects that own the data
struct tag_owner {};

/// operations using view objects, objects that do not own the data, just views data stored in other objects
struct tag_view {};

/// argument related operations, could be things like passing arguments or something else
struct tag_argument {};

/// namespace used in some form
struct tag_namespace {}; 

/// variadic is used in some form, like functions with variable number of arguments
struct tag_variadic {}; 

struct tag_detail {};        ///< detail is used in some form, like detailed information

// @API [tag: gd, type, character] [summary: global character type constants and helpers]

/// Get the constant number for character type name, names like "space", "digit" etc
uint8_t ctype_g(const std::string_view& stringCType, tag_main_type );
/// Get the constant number for character type name, names like "space", "digit" etc. This can return for more names compared version that return uint8_t
uint16_t ctype_g(const std::string_view& stringCType);
/// detect if text is integer, decimal or text
unsigned detect_ctypegroup_g( const uint8_t* puText, unsigned uLength );
inline unsigned detect_ctypegroup_g( const std::string_view& stringText ) { return detect_ctypegroup_g( (const uint8_t*)stringText.data(), (unsigned)stringText.length() ); }


/*-----------------------------------------*/ /**
 * \brief type numbers for common data types
 *
 * Numbers for common types used i gd code.
 * Using these numbers as a form of meta data in code, it will simply
 * to make code more compatible. Simplify to move data between objects.
 */
enum enumTypeNumber  // @AI [tag: gd, type, number] [llm: core] [summary: type numbers for common data types, this is central to gd code]
{
   // ## primitive types
   eTypeNumberUnknown      = 0,
   eTypeNumberBool         = 1,
   eTypeNumberInt8         = 2,
   eTypeNumberUInt8        = 3,
   eTypeNumberInt16        = 4,
   eTypeNumberUInt16       = 5,
   eTypeNumberInt32        = 6,
   eTypeNumberUInt32       = 7,
   eTypeNumberInt64        = 8,
   eTypeNumberUInt64       = 9,
   eTypeNumberFloat        = 10,
   eTypeNumberDouble       = 11,
   eTypeNumberPointer      = 12,
   eTypeNumberGuid         = 13,

   // ## derived types
   eTypeNumberString       = 14,
   eTypeNumberUtf8String   = 15,
   eTypeNumberWString      = 16,
   eTypeNumberUtf32String  = 17,
   eTypeNumberBinary       = 18,

   // ## formatted types and less used types
   eTypeNumberJson         = 19,
   eTypeNumberXml          = 20,
   eTypeNumberCsv          = 21,
   eTypeNumberVoid         = 22,
   eTypeNumberBit          = 23,
   eTypeNumberInt128       = 24,
   eTypeNumberUInt128      = 25,
   eTypeNumberInt256       = 26,
   eTypeNumberUInt256      = 27,
   eTypeNumberInt512       = 28,
   eTypeNumberUInt512      = 29,
   eTypeNumberHex          = 30,
   eTypeNumberBase32       = 31,
   eTypeNumberDateTime     = 32,
   eTypeNumberDate         = 33,
   eTypeNumberTime         = 34,
   eTypeNumberNumeric      = 35,
   eTypeNumberDecimal      = 36,
   eTypeNumberUuidString   = 37,

   eTypeNumberMAX          = 37,
   
   eTypeNumberArray        = 62,
   eTypeNumberObject       = 63,
};

/*-----------------------------------------*/ /**
 * \brief Flags for common type groups for value types
 * 
 * Group type values to make it easer to build logic around them.
 */
enum enumTypeGroup
{
   eTypeGroupNumber        = 0x0000'0100,                                      // type = number value
   eTypeGroupInteger       = 0x0000'0200,                                      // type = integer value
   eTypeGroupDecimal       = 0x0000'0400,                                      // type = decimal value
   eTypeGroupSigned        = 0x0000'0800,                                      // type = signed number value
   eTypeGroupString        = 0x0000'1000,                                      // type = string type
   eTypeGroupDate          = 0x0000'2000,                                      // type = date type
   eTypeGroupBinary        = 0x0000'4000,                                      // type = binary data
   eTypeGroupBoolean       = 0x0000'8000,                                      // type = boolean

   eTypeGroupSize08        = 0x0001'0000,                                      // size = 8 bit
   eTypeGroupSize16        = 0x0002'0000,                                      // size = 16 bit
   eTypeGroupSize32        = 0x0004'0000,                                      // size = 32 bit
   eTypeGroupSize64        = 0x0008'0000,                                      // size = 64 bit
   eTypeGroupSize128       = 0x0010'0000,                                      // size = 128 bit
   eTypeGroupSize256       = 0x0020'0000,                                      // size = 256 bit
   eTypeGroupSize512       = 0x0040'0000,                                      // size = 512 bit
};

enum enumTypeDetail
{
   eTypeDetailReference    = 0x0100'0000,                                      // reference to value
};

/*-----------------------------------------*/ /**
   * \brief Combined information for type
   *
   * Core type information used in gd code.
   * This includes type numbers, groups, sizes, and other relevant information. Trying to
   * fit all this information in 32 bits, so that we can use it in logic without
   * any ambiguity.
   */
enum enumType
{
   eTypeUnknown      = eTypeNumberUnknown,
   eTypeBool         = eTypeNumberBool       | eTypeGroupBoolean                     | eTypeGroupSize08,
   eTypeInt8         = eTypeNumberInt8       | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize08   | eTypeGroupSigned,
   eTypeInt16        = eTypeNumberInt16      | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize16   | eTypeGroupSigned,
   eTypeInt32        = eTypeNumberInt32      | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize32   | eTypeGroupSigned,
   eTypeInt64        = eTypeNumberInt64      | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize64   | eTypeGroupSigned,

   eTypeInt128       = eTypeNumberInt128     | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize128  | eTypeGroupSigned,
   eTypeInt256       = eTypeNumberInt256     | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize256  | eTypeGroupSigned,
   eTypeInt512       = eTypeNumberInt512     | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize512  | eTypeGroupSigned,

   eTypeUInt8        = eTypeNumberUInt8      | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize08,
   eTypeUInt16       = eTypeNumberUInt16     | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize16,
   eTypeUInt32       = eTypeNumberUInt32     | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize32,
   eTypeUInt64       = eTypeNumberUInt64     | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize64,

   eTypeUInt128      = eTypeNumberUInt128    | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize128,
   eTypeUInt256      = eTypeNumberUInt256    | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize256,
   eTypeUInt512      = eTypeNumberUInt512    | (eTypeGroupInteger|eTypeGroupNumber)  | eTypeGroupSize512,

   eTypeCFloat       = eTypeNumberFloat      | (eTypeGroupDecimal|eTypeGroupNumber)  | eTypeGroupSize32   | eTypeGroupSigned,
   eTypeCDouble      = eTypeNumberDouble     | (eTypeGroupDecimal|eTypeGroupNumber)  | eTypeGroupSize64   | eTypeGroupSigned,
   eTypePointer      = eTypeNumberPointer,
   eTypeGuid         = eTypeNumberGuid       | eTypeGroupBinary                      | eTypeGroupSize128,
   eTypeBinary       = eTypeNumberBinary     | eTypeGroupBinary,
   eTypeString       = eTypeNumberString     | eTypeGroupString,
   eTypeUtf8String   = eTypeNumberUtf8String | eTypeGroupString,
   eTypeWString      = eTypeNumberWString    | eTypeGroupString,
   eTypeUtf32String  = eTypeNumberUtf32String | eTypeGroupString,
   eTypeJson         = eTypeNumberJson       | eTypeGroupString,
   eTypeXml          = eTypeNumberXml        | eTypeGroupString,
   eTypeVoid         = eTypeNumberVoid,
   eTypeBit          = eTypeNumberBit        | eTypeGroupBoolean,

   eTypeRBinary      = eTypeNumberBinary     | eTypeGroupBinary                      | eTypeDetailReference,
   eTypeRString      = eTypeNumberString     | eTypeGroupString                      | eTypeDetailReference,
   eTypeRUtf8String  = eTypeNumberUtf8String | eTypeGroupString                      | eTypeDetailReference,
   eTypeRWString     = eTypeNumberWString    | eTypeGroupString                      | eTypeDetailReference,

   eTypeArray        = eTypeNumberArray                                              | eTypeDetailReference,
   eTypeObject       = eTypeNumberObject                                             | eTypeDetailReference

};

constexpr uint8_t puCharType_g[0x100] =
{
   //       0, 1, 2, 3,  4, 5, 6, 7,  8, 9, A, B,  C, D, E, F,
   /* 0 */ 00,00,00,00, 00,00,00,00, 01,01,00,00, 00,01,00,00,  /* 0   - 15  */
   /* 1 */ 00,00,00,00, 00,00,00,00, 00,00,00,00, 00,00,00,00,  /* 16  - 31  */
   /* 2 */ 01,00,07,00, 00,00,00,07, 00,00,00,00, 00,00,00,00,  /* 32  - 47   ,!,",#,$,%,&,',(,),*,+,,,-,.,/ */
   /* 3 */ 02,02,02,02, 02,02,02,02, 02,02,00,00, 00,00,00,00,  /* 48  - 63  0,1,2,3,4,5,6,7,8,9,:,;,<,=,>,? */  

   /* 4 */ 00,03,03,03, 03,03,03,03, 03,03,03,03, 03,03,03,03,  /* 64  - 79  */
   /* 5 */ 03,03,03,03, 03,03,03,03, 03,03,03,00, 00,00,00,00,  /* 80  - 95  */
   /* 6 */ 07,03,03,03, 03,03,03,03, 03,03,03,03, 03,03,03,03,  /* 96  - 111 */
   /* 7 */ 03,03,03,03, 03,03,03,03, 03,03,03,00, 00,00,00,00,  /* 112 - 127 */

   /* 8 */ 00,00,00,00, 00,00,00,00, 00,00,00,00, 00,00,00,00,  /* 128 - 143 */
   /* 9 */ 00,00,00,00, 00,00,00,00, 00,00,00,00, 00,00,00,00,  /* 144 - 159 */
   /* A */ 00,00,00,00, 00,00,00,00, 00,00,00,00, 00,00,00,00,  /* 160 - 175 */
   /* B */ 00,00,00,00, 00,00,00,00, 00,00,00,00, 00,00,00,00,  /* 176 - 191 */

   /* C */ 00,00,00,00, 00,00,00,00, 00,00,00,00, 00,00,00,00,  /* 192 - 207 */
   /* D */ 00,00,00,00, 00,00,00,00, 00,00,00,00, 00,00,00,00,  /* 208 - 223 */
   /* E */ 00,00,00,00, 00,00,00,00, 00,00,00,00, 00,00,00,00,  /* 224 - 239 */
   /* F */ 00,00,00,00, 00,00,00,00, 00,00,00,00, 00,00,00,00   /* 240 - 255 */
};




/// 256 word values with bits set to mark different character classes used in parse logic
/// 0x0020 = CHAR_GROUP_DECIMAL | CHAR_GROUP_SCIENTIFIC
/// 0x04E2 = CHAR_GROUP_ALNUM | CHAR_GROUP_SCIENTIFIC | CHAR_GROUP_HEX | CHAR_GROUP_DECIMAL | CHAR_GROUP_DIGIT (number) 
/// 0x0404 = CHAR_GROUP_ALNUM | CHAR_GROUP_ALPHABET
/// 0x0444 = CHAR_GROUP_ALNUM | CHAR_GROUP_HEX | CHAR_GROUP_ALPHABET
/// 0x04E4 = CHAR_GROUP_ALNUM | CHAR_GROUP_SCIENTIFIC | CHAR_GROUP_HEX | CHAR_GROUP_DECIMAL | CHAR_GROUP_ALPHABET
/// 0x0010 = CHAR_GROUP_QUOTE (quote)
inline constexpr uint16_t puCharGroup_g[0x100] =
{
   //   0,     1,     2,     3,     4,     5,     6,     7,     8,     9,     A,     B,     C,     D,     E,     F
   0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0001,0x0001,0x0001,0x0000,0x0001,0x0000,0x0000,0x0000, /* 0x00-0x0F */
   0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0001,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000, /* 0x10-0x1F */
   0x0001,0x0000,0x0010,0x0000,0x0000,0x0000,0x0000,0x0010,0x0000,0x0001,0x0008,0x0008,0x0000,0x0008,0x00A0,0x1008, /* 0x20-0x2F  ,!,",#,$,%,&,',(,),*,+,,,-,.,/ */
   0x04E2,0x04E2,0x04E2,0x04E2,0x04E2,0x04E2,0x04E2,0x04E2,0x04E2,0x04E2,0x0000,0x0000,0x0008,0x0008,0x0008,0x0000, /* 0x30-0x3F 0,1,2,3,4,5,6,7,8,9,:,;,<,=,>,? */
   0x0000,0x0444,0x0444,0x0444,0x0444,0x04E4,0x0444,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404, /* 0x40-0x4F @,A,B,C,D,E,F,G,H,I,J,K,L,M,N,O */
   0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0008,0x1000,0x0000,0x0008,0x0008, /* 0x50-0x5F P,Q,R,S,T,U,V,W,X,Y,Z,[,\,],^,_ */
   0x0000,0x0444,0x0444,0x0444,0x0444,0x04E4,0x0444,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404, /* 0x60-0x6F `,a,b,c,d,e,f,g,h,i,j,k,l,m,n,o */
   0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0404,0x0000,0x0000,0x0000,0x0000,0x0000, /* 0x70-0x7F p,q,r,s,t,u,v,w,x,y,z,{,|,},~*/
   0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000, /* 0x80-0x8F */
   0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000, /* 0x90-0x9F */
   0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000, /* 0xA0-0xAF */
   0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000, /* 0xB0-0xBF */
   0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000, /* 0xC0-0xCF */
   0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000, /* 0xD0-0xDF */
   0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000, /* 0xE0-0xEF */
   0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000, /* 0xF0-0xFF */
};



namespace detail {
   /// get the type number part
   constexpr uint32_t type_number_g( unsigned uType ) { return (uType & 0x000000ff); }
   /// get the type group part
   constexpr uint32_t type_group_g( unsigned uType ) { return (uType & 0x0000ff00); }
   /// get the type size part
   constexpr uint32_t type_size_g( unsigned uType ) { return (uType & 0x00ff0000); }

   /// helper method used to convert one or two character string into 32 bit value
   constexpr uint32_t hash_type16( std::string_view stringType )
   {                                                                                               assert( stringType[0] != 0 );
      uint32_t uHashValue = (uint32_t)stringType[0];
      uHashValue += (uint32_t)stringType[1] << 8;

      return uHashValue;
   }

   /// helper method used to convert first four characters into 32 bit unsigned integer value
   constexpr uint32_t hash_type( std::string_view stringType )
   {
      return static_cast<uint32_t>(stringType[0]) 
         | (static_cast<uint32_t>(stringType[1]) << 8)
         | (static_cast<uint32_t>(stringType[2]) << 16)
         | (static_cast<uint32_t>(stringType[3]) << 24);
   }

   /// helper method used to convert first four characters into 32 bit unsigned integer value
   constexpr uint32_t hash_type24( std::string_view stringType )
   {
      return static_cast<uint32_t>(stringType[0]) 
         | (static_cast<uint32_t>(stringType[1]) << 8)
         | (static_cast<uint32_t>(stringType[2]) << 16);
   }


   /// helper method used to convert first four characters into 64 bit value
   constexpr uint64_t hash_type64( std::string_view stringType )
   {                                                                                               assert( stringType.empty() == false );
      uint64_t uHashValue = static_cast<uint64_t>(static_cast<unsigned char>(stringType[0]));
      if( stringType.length() > 1 ) { uHashValue |= static_cast<uint64_t>(static_cast<unsigned char>(stringType[1])) << 8; }
      else return uHashValue;
      if( stringType.length() > 2 ) { uHashValue |= static_cast<uint64_t>(static_cast<unsigned char>(stringType[2])) << 16; }
      else return uHashValue;
      if( stringType.length() > 3 ) { uHashValue |= static_cast<uint64_t>(static_cast<unsigned char>(stringType[3])) << 24; }
      else return uHashValue;
      if( stringType.length() > 4 ) { uHashValue |= static_cast<uint64_t>(static_cast<unsigned char>(stringType[4])) << 32; }
      else return uHashValue;
      if( stringType.length() > 5 ) { uHashValue |= static_cast<uint64_t>(static_cast<unsigned char>(stringType[5])) << 40; }
      else return uHashValue;
      if( stringType.length() > 6 ) { uHashValue |= static_cast<uint64_t>(static_cast<unsigned char>(stringType[6])) << 48; }
      else return uHashValue;
      if( stringType.length() > 7 ) { uHashValue |= static_cast<uint64_t>(static_cast<unsigned char>(stringType[7])) << 56; }
      else return uHashValue;

      return uHashValue;
   }

   constexpr bool is_boolean( uint32_t uType )   { return (uType & eTypeGroupBoolean) == eTypeGroupBoolean; }
   constexpr bool is_number( uint32_t uType )    { return (uType & eTypeGroupNumber) == eTypeGroupNumber; }
   constexpr bool is_integer( uint32_t uType )   { return (uType & eTypeGroupInteger) == eTypeGroupInteger; }
   constexpr bool is_decimal( uint32_t uType )   { return (uType & eTypeGroupDecimal) == eTypeGroupDecimal; }
   constexpr bool is_date( uint32_t uType )      { return (uType & eTypeGroupDate) == eTypeGroupDate; }
   constexpr bool is_string( uint32_t uType )    { return (uType & eTypeGroupString) == eTypeGroupString; }
   constexpr bool is_binary( uint32_t uType )    { return (uType & eTypeGroupBinary) == eTypeGroupBinary; }

   /** ---------------------------------------------------------------------------
    * @brief Fast string matching using 4-byte hash prefix
    * 
    * compares first 4 characters using hash for speed
    * 
    * @param stringPattern The pattern string to match against
    * @param stringValue The value string to check
    * @return true if strings match, false otherwise
    */
   constexpr bool hash_match_g( std::string_view stringPattern, std::string_view stringValue )
   {                                                                          assert( stringPattern.length() >= 4 && stringValue.length() >= 4 );
      // Fast hash comparison of first 4 characters
      return ( hash_type(stringPattern) == hash_type(stringValue) );
   }

   /// Overload for const char* pattern
   constexpr bool hash_match_g( const char* stringPattern, std::string_view stringValue )
   {
      return hash_match_g( std::string_view(stringPattern), stringValue );
   }


   // @API [tag: gd, size] [summary: find out size for value type]
   constexpr bool is_size8_g(unsigned uType) { return (uType & eTypeGroupSize08) == eTypeGroupSize08; }
   constexpr bool is_size16_g(unsigned uType) { return (uType & eTypeGroupSize16) == eTypeGroupSize16; }
   constexpr bool is_size32_g(unsigned uType) { return (uType & eTypeGroupSize32) == eTypeGroupSize32; }
   constexpr bool is_size64_g(unsigned uType) { return (uType & eTypeGroupSize64) == eTypeGroupSize64; }
   constexpr bool is_size128_g(unsigned uType) { return (uType & eTypeGroupSize128) == eTypeGroupSize128; }
   constexpr bool is_size256_g(unsigned uType) { return (uType & eTypeGroupSize256) == eTypeGroupSize256; }
   constexpr bool is_size512_g(unsigned uType) { return (uType & eTypeGroupSize512) == eTypeGroupSize512; }
}

// ## helper methods used to check if type is of specific type

constexpr bool is_boolean_g(unsigned uType) { return detail::is_boolean(uType); }
constexpr bool is_number_g(unsigned uType) { return detail::is_number(uType); }
constexpr bool is_integer_g(unsigned uType) { return detail::is_integer(uType); }
constexpr bool is_decimal_g(unsigned uType) { return detail::is_decimal(uType); }
constexpr bool is_date_g(unsigned uType) { return detail::is_date(uType); }
constexpr bool is_string_g(unsigned uType) { return detail::is_string(uType); }
constexpr bool is_binary_g(unsigned uType) { return detail::is_binary(uType); }

// ## helper methods used to cast values to specific types, with assert to check if value is in range for type

template <typename TYPE> 
constexpr uint8_t cast_u8_g( TYPE uValue ) { assert( uValue <= std::numeric_limits<uint8_t>::max() ); return static_cast<uint8_t>(uValue); }
template <typename TYPE> 
constexpr uint16_t cast_u16_g( TYPE uValue ) { assert( uValue <= std::numeric_limits<uint16_t>::max() ); return static_cast<uint16_t>(uValue); }
template <typename TYPE> 
constexpr uint32_t cast_u32_g( TYPE uValue ) { assert( uValue <= std::numeric_limits<uint32_t>::max() ); return static_cast<uint32_t>(uValue); }
template <typename TYPE> 
constexpr int32_t cast_i32_g( TYPE uValue )
{
   if constexpr( std::is_signed_v<TYPE> ) { assert( uValue >= std::numeric_limits<int32_t>::min() ); }
   assert( uValue <= std::numeric_limits<int32_t>::max() );
   return static_cast<int32_t>(uValue);
}


/** ---------------------------------------------------------------------------
 * @brief Is type number a c primitive value
 * @param eTypeNumber type to check for primitive
 * @return true if primitive, false if not
*/
constexpr bool is_primitive_g( enumTypeNumber eTypeNumber )
{
   return static_cast<unsigned>( eTypeNumber ) > static_cast<unsigned>( eTypeUnknown ) && static_cast<unsigned>( eTypeNumber ) <= static_cast<unsigned>( eTypeNumberPointer );
}

/// wrapper, cast to `enumTypeNumber`
constexpr bool is_primitive_g( unsigned uTypeNumber ) { return is_primitive_g( static_cast<enumTypeNumber>( uTypeNumber & 0x000000ff ) ); }

/// Check if reference flag is set, what this is used for depends on object but may be that this item is stored as a reference (pointer)
constexpr bool is_reference_g( unsigned uType ) { return uType & eTypeDetailReference; }

/** ---------------------------------------------------------------------------
 * @brief extract group type from complete type
 * @param uType complete type
 * @return unsigned group part from complete value type
*/
constexpr unsigned value_group_type_g( unsigned uType ) { return (uType & 0x0000ff00); }

/// @brief Get size for type number, this is the needed size in memory to store values of the type
constexpr unsigned value_size_g(enumTypeNumber eTypeNumber)
{
   switch( eTypeNumber )
   {
   case eTypeNumberUnknown : return 0;    
   case eTypeNumberBool : return sizeof(uint8_t);
   case eTypeNumberInt8 : return sizeof(int8_t);       
   case eTypeNumberUInt8 : return sizeof(uint8_t);
   case eTypeNumberInt16 : return sizeof(int16_t);
   case eTypeNumberUInt16 : return sizeof(uint16_t);
   case eTypeNumberInt32 : return sizeof(int32_t);
   case eTypeNumberUInt32 : return sizeof(uint32_t);
   case eTypeNumberInt64 : return sizeof(int64_t);
   case eTypeNumberUInt64 : return sizeof(uint64_t);
   case eTypeNumberFloat : return sizeof(float);
   case eTypeNumberDouble : return sizeof(double);
   case eTypeNumberPointer : return sizeof(void*);
   case eTypeNumberGuid : return  16;
   case eTypeNumberString : return 0;     
   case eTypeNumberUtf8String : return 0; 
   case eTypeNumberWString : return 0;    
   case eTypeNumberUtf32String : return 0;
   case eTypeNumberBinary : return 0;     
   case eTypeNumberJson : return 0;       
   case eTypeNumberXml : return 0;        
   case eTypeNumberVoid : return 0;       
   case eTypeNumberBit : return sizeof(uint8_t);        
   case eTypeNumberInt128 : return sizeof(uint64_t) + sizeof(uint64_t);
   case eTypeNumberUInt128 : return sizeof(uint64_t) + sizeof(uint64_t);
   case eTypeNumberHex : return 0;        
   case eTypeNumberBase32 : return 0;     
   case eTypeNumberDateTime : return sizeof(double);
   case eTypeNumberDate : return sizeof(double);
   case eTypeNumberTime : return sizeof(double);
   case eTypeNumberNumeric : return 0;    
   case eTypeNumberDecimal : return 0;    
   case eTypeNumberUuidString : return 0; 
   default: return 0;
   }
}

/** ---------------------------------------------------------------------------
 * @brief get size for type number
 * Size is the needed size in memory to store values of the type
 * @param uTypeNumber type value size is returned for
 * @return unsigned size in bytes for type
*/
constexpr unsigned value_size_g( unsigned uTypeNumber )
{
   return value_size_g( static_cast<enumTypeNumber>(uTypeNumber & 0x00000000ff) );
}

/** ---------------------------------------------------------------------------
 * @brief Return column memory size needed to store data for type number
 * This method returns known size for specific types in bytes. Note that string types adds size for
 * zero termination.
 * @param uTypeNumber type number size is returned for
 * @param uCount number of values of type to calculate size for
 * @return size for type
*/
constexpr unsigned value_size_g(unsigned uTypeNumber, unsigned uCount)
{
   switch( uTypeNumber & 0x00000000ff )
   {
   case eTypeNumberUnknown : return 0;    
   case eTypeNumberBool : return sizeof(uint8_t) * uCount;
   case eTypeNumberInt8 : return sizeof(int8_t) * uCount;       
   case eTypeNumberUInt8 : return sizeof(uint8_t) * uCount;
   case eTypeNumberInt16 : return sizeof(int16_t) * uCount;
   case eTypeNumberUInt16 : return sizeof(uint16_t) * uCount;
   case eTypeNumberInt32 : return sizeof(int32_t) * uCount;
   case eTypeNumberUInt32 : return sizeof(uint32_t) * uCount;
   case eTypeNumberInt64 : return sizeof(int64_t) * uCount;
   case eTypeNumberUInt64 : return sizeof(uint64_t) * uCount;
   case eTypeNumberFloat : return sizeof(float) * uCount;
   case eTypeNumberDouble : return sizeof(double) * uCount;
   case eTypeNumberPointer : return sizeof(void*) * uCount;
   case eTypeNumberGuid : return 16 * uCount;
   case eTypeNumberString : return (sizeof(int8_t) * uCount) + sizeof(int8_t);
   case eTypeNumberUtf8String : return (sizeof(uint8_t) * uCount) + sizeof(int8_t); 
   case eTypeNumberWString : return (sizeof(uint16_t) * uCount) + sizeof(uint16_t);
   case eTypeNumberUtf32String : return (sizeof(uint32_t) * uCount) + sizeof(uint32_t);
   case eTypeNumberBinary : return sizeof(uint8_t) * uCount;     
   case eTypeNumberJson : return sizeof(uint8_t) * uCount;
   case eTypeNumberXml : return sizeof(uint8_t) * uCount;
   case eTypeNumberVoid : return 0;       
   case eTypeNumberBit : return sizeof(uint8_t) * uCount;        
   case eTypeNumberUInt128 : return (sizeof(uint64_t) + sizeof(uint64_t)) * uCount;
   case eTypeNumberDecimal : return 0; 
   default: return 0;
   }
}


/** -------------------------------------------------------------------------- validate_number_type_g
 * @brief Checks if type number is a valid type
 * The lower byte in  number is used to set number type
 * @param uTypeNumber type to check
 * @return true if type is ok, false if not
*/
constexpr bool validate_number_type_g( unsigned uTypeNumber )
{
   unsigned uCheckType = uTypeNumber & 0x000000ff;
   return uCheckType < eTypeNumberMAX;
}

/// @brief calculate the max size in text for number fixed types
constexpr unsigned value_textsize_g(enumTypeNumber eTypeNumber)
{
   switch( eTypeNumber )
   {
   case eTypeNumberUnknown: return 0;
   case eTypeNumberBool: return 5; // "false"
   case eTypeNumberInt8: return 4;
   case eTypeNumberUInt8: return 3;
   case eTypeNumberInt16: return 6;
   case eTypeNumberUInt16: return 5;
   case eTypeNumberInt32: return 11;
   case eTypeNumberUInt32: return 10;
   case eTypeNumberInt64: return 20;
   case eTypeNumberUInt64: return 20;
   case eTypeNumberFloat: return 24; // max text size for float is around 24 characters
   case eTypeNumberDouble: return 25; // max text size for double is around 25 characters
   case eTypeNumberPointer: return sizeof( void* ) * 2; // pointer size in hex
   case eTypeNumberGuid: return 36; // standard guid format is 36 characters
   default: return 0;
   } 
}

/// @brief calculate the max size in text for number fixed types
constexpr unsigned value_textsize_g( unsigned uTypeNumber )
{
   return value_textsize_g( static_cast<enumTypeNumber>(uTypeNumber & 0x00000000ff) );
}

/** ---------------------------------------------------------------------------
 * @brief Convert type name from string to constant type value
 @code
enumType eType = type_g("int32");   assert( eType == eTypeInt32 );
eType = type_g("int8");             assert( eType == eTypeInt8 );
 @endcode
 * @param stringType type sent as string
 * @return {enumType} type constant
*/
constexpr enumType type_g( std::string_view stringType )
{                                                                                                  assert( stringType.length() >= 2 );
   using namespace detail;

   enumType eType = eTypeUnknown;

   // ## Handle 2-character Rust types first (u8, i8)
   if( stringType.length() == 2 )
   {
      uint32_t uTypeName = hash_type16( stringType );
      switch( uTypeName )
      {
      case hash_type16("u8"): eType = eTypeUInt8;  break;
      case hash_type16("i8"): eType = eTypeInt8;  break;
      default: break;
      }
      if( eType != eTypeUnknown ) return eType;
   }

   // ## Handle 3-character Rust types (u16, i16, u32, i32, u64, i64, f32, f64)
   if( stringType.length() == 3 )
   {
      uint32_t uTypeName = hash_type24( stringType );
      switch( uTypeName )
      {
      case hash_type24("u16"): eType = eTypeUInt16;  break;                   // unsigned 16-bit integer
      case hash_type24("i16"): eType = eTypeInt16;  break;                    // signed 16-bit integer
      case hash_type24("u32"): eType = eTypeUInt32;  break;                   // unsigned 32-bit integer
      case hash_type24("i32"): eType = eTypeInt32;  break;                    // signed 32-bit integer
      case hash_type24("u64"): eType = eTypeUInt64;  break;                   // unsigned 64-bit integer
      case hash_type24("i64"): eType = eTypeInt64;  break;                    // signed 64-bit integer
      case hash_type24("f32"): eType = eTypeCFloat;  break;                   // 32-bit floating-point number
      case hash_type24("f64"): eType = eTypeCDouble;  break;                  // 64-bit floating-point number
      default: break;
      }
      if( eType != eTypeUnknown ) return eType;
   }   

   uint32_t uTypeName = hash_type( stringType ); 

   // ## Handle C++ types
   switch( uTypeName )
   {
   case hash_type("unkn"): eType = eTypeUnknown;  break;                      // unknown (0)
   case hash_type("null"): eType = eTypeUnknown;  break;                      // null, like unknown (0)

   case hash_type("bina"): eType = eTypeBinary;  break;                       // binary
   case hash_type("bool"): eType = eTypeBool;  break;                         // bool
   case hash_type("doub"): eType = eTypeCDouble;  break;                      // double
   case hash_type("floa"): eType = eTypeCFloat;  break;                       // float

   case hash_type("i128"): eType = eTypeInt128;  break;                       // int128
   case hash_type("i256"): eType = eTypeInt256;  break;                       // int256
   case hash_type("i512"): eType = eTypeInt512;  break;                       // int512

   case hash_type("int8"): eType = eTypeInt8;  break;                         // int8
   case hash_type("int1"): eType = eTypeInt16;  break;                        // int16
   case hash_type("int3"): eType = eTypeInt32;  break;                        // int32
   case hash_type("int6"): eType = eTypeInt64;  break;                        // int64
   case hash_type("poin"): eType = eTypePointer;  break;                      // pointer

   case hash_type("rbin"): eType = eTypeRBinary;  break;                      // rbinary (binary reference)
   case hash_type("rstr"): eType = eTypeRString;  break;                      // rstring (string reference)
   case hash_type("rutf"): eType = eTypeRUtf8String;  break;                  // rutf8 (utf8 reference)

   case hash_type("stri"): eType = eTypeString;  break;

   case hash_type("u128"): eType = eTypeUInt128;  break;                      // uint128
   case hash_type("u256"): eType = eTypeUInt256;  break;                      // uint256
   case hash_type("u512"): eType = eTypeUInt512;  break;                      // uint512

   case hash_type("uint"):                                                    // uint8, uint16, uint32, uint64
      {
         if( stringType[4] == '8' ) eType = eTypeUInt8;
         else if( stringType[4] == '1' ) eType = eTypeUInt16;
         else if( stringType[4] == '3' ) eType = eTypeUInt32;
         else if( stringType[4] == '6' ) eType = eTypeUInt64;
         else { static_assert("invalid type name"); assert( false ); }
      }
      break;
   case hash_type("uuid"): eType = eTypeGuid;  break;                         // uuid
   case hash_type("utf8"): eType = eTypeUtf8String;  break;                   // utf8
   case hash_type("wstr"): eType = eTypeWString;  break;                      // wstring
   case hash_type("utf3"): eType = eTypeUtf32String;  break;                  // uft32
   default: assert(false);
   }

   return eType;
}

/** ---------------------------------------------------------------------------
 * @brief Validate a type string.
 *
 * @param stringType The type string to validate.
 * @return constexpr bool True if the type string is valid, false otherwise.
 */
constexpr bool validate_type_g(std::string_view stringType)
{
   return type_g(stringType) != eTypeUnknown;
}

/** ---------------------------------------------------------------------------
 * @brief Get the enumType for a given type.
 *
 * @tparam TYPE The type to get the enumType for.
 * @return constexpr enumType The enumType for the given type.
 */
template<typename TYPE>
constexpr enumType type_g( TYPE, tag_ask_compiler )
{
   if      constexpr( std::is_same<bool, TYPE>::value ) return eTypeBool;
   else if constexpr( std::is_same<int8_t, TYPE>::value ) return eTypeInt8;
   else if constexpr( std::is_same<uint8_t, TYPE>::value ) return eTypeUInt8;
   else if constexpr( std::is_same<int16_t, TYPE>::value ) return eTypeInt16;
   else if constexpr( std::is_same<uint16_t, TYPE>::value ) return eTypeUInt16;
   else if constexpr( std::is_same<int32_t, TYPE>::value ) return eTypeInt32;
   else if constexpr( std::is_same<uint32_t, TYPE>::value ) return eTypeUInt32;
   else if constexpr( std::is_same<int64_t, TYPE>::value ) return eTypeInt64;
   else if constexpr( std::is_same<uint64_t, TYPE>::value ) return eTypeUInt64;
   else if constexpr( std::is_same<float, TYPE>::value ) return eTypeCFloat;
   else if constexpr( std::is_same<double, TYPE>::value ) return eTypeCDouble;
   else if constexpr( std::is_same<void*, TYPE>::value ) return eTypePointer;
   else if constexpr( std::is_same<char*, TYPE>::value ) return eTypeString;
   else if constexpr( std::is_same<std::string_view, TYPE>::value ) return eTypeString;
   else if constexpr( std::is_same<std::string, TYPE>::value ) return eTypeString;
   else if constexpr( std::is_same<std::wstring_view, TYPE>::value ) return eTypeWString;
   else if constexpr( std::is_same<std::wstring, TYPE>::value ) return eTypeWString;
   //else static_assert( false, "Invalid type");
}

template<typename TYPE>
constexpr enumType type_g( tag_ask_compiler )
{
   if      constexpr( std::is_same<bool, TYPE>::value ) return eTypeBool;
   else if constexpr( std::is_same<int8_t, TYPE>::value ) return eTypeInt8;
   else if constexpr( std::is_same<uint8_t, TYPE>::value ) return eTypeUInt8;
   else if constexpr( std::is_same<int16_t, TYPE>::value ) return eTypeInt16;
   else if constexpr( std::is_same<uint16_t, TYPE>::value ) return eTypeUInt16;
   else if constexpr( std::is_same<int32_t, TYPE>::value ) return eTypeInt32;
   else if constexpr( std::is_same<uint32_t, TYPE>::value ) return eTypeUInt32;
   else if constexpr( std::is_same<int64_t, TYPE>::value ) return eTypeInt64;
   else if constexpr( std::is_same<uint64_t, TYPE>::value ) return eTypeUInt64;
   else if constexpr( std::is_same<float, TYPE>::value ) return eTypeCFloat;
   else if constexpr( std::is_same<double, TYPE>::value ) return eTypeCDouble;
   else if constexpr( std::is_same<void*, TYPE>::value ) return eTypePointer;
   else if constexpr( std::is_same<char*, TYPE>::value ) return eTypeString;
   else if constexpr( std::is_same<std::string_view, TYPE>::value ) return eTypeString;
   else if constexpr( std::is_same<std::string, TYPE>::value ) return eTypeString;
   else if constexpr( std::is_same<std::wstring_view, TYPE>::value ) return eTypeWString;
   else if constexpr( std::is_same<std::wstring, TYPE>::value ) return eTypeWString;
   //else static_assert( false, "Invalid type");
}

/// To fix the fucking issue with strict aliasing, we need to use memcpy to copy the value from one type to another.
template <typename TYPE>
inline TYPE cast_g(const void* pFrom) {                                                            static_assert( std::is_trivially_copyable_v<TYPE>, "cast_g requires trivially copyable TYPE" ); assert(pFrom != nullptr);
   TYPE value_;
   std::memcpy(&value_, pFrom, sizeof(TYPE));
   return value_;
}

/**
 * \brief Used to help write compiler code where type gets a name
 *
 * With this class the string literal `_ctype` works and cname can be used to
 * pase a type name in other classes
 */
struct cname
{
// ## construction ------------------------------------------------------------
   cname() {}
   cname( const std::string_view& stringCName, tag_construct ): m_stringCName(stringCName) {}
// copy
   cname(const cname& o) { common_construct(o); }
// assign
   cname& operator=(const cname& o) { common_construct(o); return *this; }

// common copy
   void common_construct(const cname& o) { m_stringCName = o.m_stringCName; }

// ## methods -----------------------------------------------------------------

/** \name DEBUG
*///@{

//@}

// ## attributes --------------------------------------------------------------
   std::string_view m_stringCName;

};

inline cname operator ""_ctype(const char* pbszCType, size_t uSize) {
   return cname( std::string_view{ pbszCType, uSize }, tag_construct{});
}

// ## type characters

constexpr uint8_t CHAR_TYPE_SPACE           = 01;
constexpr uint8_t CHAR_TYPE_DIGIT           = 02;
constexpr uint8_t CHAR_TYPE_ALPHABET        = 03;
constexpr uint8_t CHAR_TYPE_OPERATOR        = 04;
constexpr uint8_t CHAR_TYPE_BRACKET         = 05;
constexpr uint8_t CHAR_TYPE_PUNCTUATOR      = 06;
constexpr uint8_t CHAR_TYPE_QUOTE           = 07;

/// Return type bit for named type
constexpr uint8_t cchartype_g(const std::string_view& stringCType, tag_main_type)
{
   if( stringCType == "space" )              return CHAR_TYPE_SPACE;
   else if( stringCType == "digit" )         return CHAR_TYPE_DIGIT;
   else if( stringCType == "alphabet" )      return CHAR_TYPE_ALPHABET;
   else if( stringCType == "alpha" )         return CHAR_TYPE_ALPHABET;
   else if( stringCType == "bracket" )       return CHAR_TYPE_BRACKET;
   else if( stringCType == "operator" )      return CHAR_TYPE_OPERATOR;
   else if( stringCType == "punctuator" )    return CHAR_TYPE_PUNCTUATOR;
   else if( stringCType == "quote" )         return CHAR_TYPE_QUOTE;

   return 0;
}



// ## group characters

constexpr uint16_t CHAR_GROUP_SPACE          = 0b0000'0000'0000'0001;          /// 0x0001    1     Space characters
constexpr uint16_t CHAR_GROUP_DIGIT          = 0b0000'0000'0000'0010;          /// 0x0002    2     digits (only numbers)
constexpr uint16_t CHAR_GROUP_ALPHABET       = 0b0000'0000'0000'0100;          /// 0x0004    4     Alphabet characters A-Z and a-z
constexpr uint16_t CHAR_GROUP_OPERATOR       = 0b0000'0000'0000'1000;          /// 0x0008    8     Operators like + - * /
constexpr uint16_t CHAR_GROUP_QUOTE          = 0b0000'0000'0001'0000;          /// 0x0010    16    Quote characters are ' " `
constexpr uint16_t CHAR_GROUP_DECIMAL        = 0b0000'0000'0010'0000;          /// 0x0020    32    Decimal character are .
constexpr uint16_t CHAR_GROUP_HEX            = 0b0000'0000'0100'0000;          /// 0x0040    64    Hexadecimal characters like 0-9, a-f and A-F
constexpr uint16_t CHAR_GROUP_SCIENTIFIC     = 0b0000'0000'1000'0000;          /// 0x0080    128   Scientific characters are things . E for exponent and space that is alowed
constexpr uint16_t CHAR_GROUP_PUNCTUATION    = 0b0000'0001'0000'0000;          /// 0x0100    256   Characters like . ? : , ; !
constexpr uint16_t CHAR_GROUP_BRACKET        = 0b0000'0001'0000'0000;          /// 0x0200    512   Brackets are ( ) [ ] { }
constexpr uint16_t CHAR_GROUP_ALNUM          = 0b0000'0010'0000'0000;          /// 0x0400    1024  Digit, alphabet charatcter or underscore _
constexpr uint16_t CHAR_GROUP_XML            = 0b0000'0100'0000'0000;          /// 0x0800    2048  XML specific charcters are < > & ! ?
constexpr uint16_t CHAR_GROUP_FILE           = 0b0000'1000'0000'0000;          /// 0x1000    4096  Characters specific to file names


/// Return type bit for named type
/// Use the string literal `_ctype` to check character group
constexpr uint16_t ctype_g(const std::string_view& stringCType , tag_ask_compiler)
{
        if( stringCType == "space" )         return CHAR_GROUP_SPACE;
   else if( stringCType == "digit" )         return CHAR_GROUP_DIGIT;
   else if( stringCType == "alphabet" )      return CHAR_GROUP_ALPHABET;
   else if( stringCType == "alpha" )         return CHAR_GROUP_ALPHABET;
   else if( stringCType == "operator" )      return CHAR_GROUP_OPERATOR;
   else if( stringCType == "quote" )         return CHAR_GROUP_QUOTE;
   else if( stringCType == "decimal" )       return CHAR_GROUP_DECIMAL;
   else if( stringCType == "hex" )           return CHAR_GROUP_HEX;
   else if( stringCType == "scientific" )    return CHAR_GROUP_SCIENTIFIC;
   else if( stringCType == "punctuation" )   return CHAR_GROUP_PUNCTUATION;
   else if( stringCType == "bracket" )       return CHAR_GROUP_BRACKET;
   else if( stringCType == "alnum" )         return CHAR_GROUP_ALNUM;
   else if( stringCType == "xml" )           return CHAR_GROUP_XML;
   else if( stringCType == "file" )          return CHAR_GROUP_FILE;

   return 0;
}

inline uint8_t ctype_g(uint8_t uCharacter, tag_main_type ) { return puCharType_g[uCharacter]; }

constexpr uint16_t ctype_g(const cname& cname) { return ctype_g( cname.m_stringCName, tag_ask_compiler{}); }

/// check if character matches group number 
inline bool is_ctype_g(char ch, uint16_t uCType) {
   return (puCharGroup_g[uint8_t(ch)] & uCType) == uCType;
}


/// @brief check if character belong to a specific character group
/// Very fast to check what type of character it is
/// Sample: `if(gd::types::is_ctype_g('1', "digit"_ctype) == true)`
inline bool is_ctype_g(char ch, const cname& cname_) {
   auto uCType = ctype_g( cname_ );
   return (puCharGroup_g[uint8_t(ch)] & uCType ) == uCType;
}

/// Get ctype flags for character code
inline uint16_t get_ctype_g( uint8_t u ) { return puCharGroup_g[u]; }


/** ---------------------------------------------------------------------------
 * @brief return name for type
 * Type is found in first byte where the gd type number logic is used
 * 
 * @code
// Sample to show how to get type name from table called table_column_buffer
gd::table::table_column_buffer tableIterate( 100 );
tableIterate.column_add( { { "int64", 0, "c1"}, { "int32", 0, "c2"}, { "int16", 0, "c3"} }, gd::table::tag_type_name{} );
tableIterate.prepare();

auto columns_ = tableIterate.columns();
for( auto& it : columns_ ) { std::cout << gd::types::type_name_g( it.ctype() ); }
 * @endcode
 * 
 * @param uType type value type name is returned for
 * @return std::string_view name for type
*/
constexpr std::string_view type_name_g(uint32_t uType)
{
   switch( uType & 0x000000ff )
   {
   case eTypeNumberUnknown: return "unknown";
   case eTypeNumberBool: return "boolean";
   case eTypeNumberInt8: return "int8";
   case eTypeNumberInt16: return "int16";
   case eTypeNumberInt32: return "int32";
   case eTypeNumberInt64: return "int64";
   case eTypeNumberUInt8: return "uint8";
   case eTypeNumberUInt16: return "uint16";
   case eTypeNumberUInt32: return "uint32";
   case eTypeNumberUInt64: return "uint64";
   case eTypeNumberFloat: return "float";
   case eTypeNumberDouble: return "double";
   case eTypeNumberGuid:  return "guid";
   case eTypeNumberUtf8String: return "utf8";
   case eTypeNumberUtf32String: return "utf32";
   case eTypeNumberString: return "string";
   case eTypeNumberWString: return "wstring";
   case eTypeNumberBinary:  return "binary";
   case eTypeNumberJson: return "json";
   case eTypeNumberXml: return "xml";
   case eTypeNumberVoid: return "void";
   case eTypeNumberBit: return "bit";
   case eTypeNumberInt128: return "i128";
   case eTypeNumberUInt128: return "u128";
   case eTypeNumberInt256: return "i256";
   case eTypeNumberUInt256: return "u256";
   case eTypeNumberInt512: return "i512";
   case eTypeNumberUInt512: return "u512";
   case eTypeNumberHex: return "hex";
   case eTypeNumberBase32: return "base32";
   case eTypeNumberDateTime: return "datetime";
   case eTypeNumberDate: return "date";
   case eTypeNumberTime: return "time";
   case eTypeNumberNumeric: return "numeric";
   case eTypeNumberDecimal: return "decimal";
   case eTypeNumberUuidString: return "uuid";
      break;
   }

   return std::string_view();
}

/** ---------------------------------------------------------------------------
 * @brief Returns the JavaScript name for a given type.
 */
constexpr std::string_view type_javascript_name_g(uint32_t uType)
{
   switch (uType)
   {
   case eTypeNumberUnknown:      return "undefined";
   case eTypeNumberBool:         return "boolean";
   case eTypeNumberInt8:         return "number";
   case eTypeNumberUInt8:        return "number";
   case eTypeNumberInt16:        return "number";
   case eTypeNumberUInt16:       return "number";
   case eTypeNumberInt32:        return "number";
   case eTypeNumberUInt32:       return "number";
   case eTypeNumberInt64:        return "number";
   case eTypeNumberUInt64:       return "number";
   case eTypeNumberFloat:        return "number";
   case eTypeNumberDouble:       return "number";
   case eTypeNumberPointer:      return "object";
   case eTypeNumberGuid:         return "string";
   case eTypeNumberString:       return "string";
   case eTypeNumberUtf8String:   return "string";
   case eTypeNumberWString:      return "string";
   case eTypeNumberUtf32String:  return "string";
   case eTypeNumberBinary:       return "object";
   case eTypeNumberJson:         return "string";
   case eTypeNumberXml:          return "string";
   case eTypeNumberCsv:          return "string";
   case eTypeNumberVoid:         return "undefined";
   case eTypeNumberBit:          return "boolean";
   case eTypeNumberInt128:       return "bigint";
   case eTypeNumberUInt128:      return "bigint";
   case eTypeNumberInt256:       return "bigint";
   case eTypeNumberUInt256:      return "bigint";
   case eTypeNumberInt512:       return "bigint";
   case eTypeNumberUInt512:      return "bigint";
   case eTypeNumberHex:          return "string";
   case eTypeNumberBase32:       return "string";
   case eTypeNumberDateTime:     return "object";
   case eTypeNumberDate:         return "object";
   case eTypeNumberTime:         return "object";
   case eTypeNumberNumeric:      return "number";
   case eTypeNumberDecimal:      return "number";
   case eTypeNumberUuidString:   return "string";
   case eTypeNumberArray:        return "object";
   case eTypeNumberObject:       return "object";
   default:                      return "undefined";
   }
}

constexpr uint32_t typenumber_to_type_g(uint32_t uType)
{
   switch( uType & 0x000000ff )
   {
   case eTypeNumberUnknown: return eTypeUnknown;
   case eTypeNumberBool: return eTypeBool;
   case eTypeNumberInt8: return eTypeInt8;
   case eTypeNumberInt16: return eTypeInt16;
   case eTypeNumberInt32: return eTypeInt32;
   case eTypeNumberInt64: return eTypeInt64;
   case eTypeNumberUInt8: return eTypeUInt8;
   case eTypeNumberUInt16: return eTypeUInt16;
   case eTypeNumberUInt32: return eTypeUInt32;
   case eTypeNumberUInt64: return eTypeUInt64;
   case eTypeNumberFloat: return eTypeCFloat;
   case eTypeNumberDouble: return eTypeCDouble;
   case eTypeNumberGuid:  return eTypeGuid;
   case eTypeNumberUtf8String: return eTypeUtf8String;
   case eTypeNumberUtf32String: return eTypeUtf32String;
   case eTypeNumberString: return eTypeString;
   case eTypeNumberWString: return eTypeWString;
   case eTypeNumberBinary:  return eTypeBinary;
      break;
   default: assert(false);
   }

   return eTypeUnknown;
}


/** ---------------------------------------------------------------------------
 * @brief Convert type names to vector with type numbers
 * @param listName list with names that is converted to type numbers
 * @return std::vector<unsigned> vector with type numbers for type names
*/
inline std::vector<unsigned> types_g( std::initializer_list< const char*> listName )
{
   std::vector<unsigned> vectorType;
   for( auto it : listName )
   {
      vectorType.push_back( type_g( it ) );
   }

   return vectorType;
}

/** ---------------------------------------------------------------------------
 * @brief Convert type names to vector with type numbers
 * @param listName list with names that is converted to type numbers
 * @return std::vector<unsigned> vector with type numbers for type names
*/
inline std::vector<unsigned> types_g( std::vector<std::string_view> vectorName )
{
   std::vector<unsigned> vectorType;
   for( auto& it : vectorName )
   {
      vectorType.push_back( type_g( it ) );
   }

   return vectorType;
}


enum enumAlign
{
   enumAlignLeft    = 0b0000'0000,                                             // left align (default)
   enumAlignRight   = 0b0000'0001,                                             // right align
   enumAlignCenter  = 0b0000'0010,                                             // center align
   enumAlignTop     = 0b0000'0000,                                             // top align (default)
   enumAlignBottom  = 0b0000'0100,                                             // bottom align
   enumAlignMiddle  = 0b0000'1000,                                             // middle align
};

/** ---------------------------------------------------------------------------
 * @brief return alignment for type
 * @param eTypeNumber type alignment is returned for
 * @return alignment flags for type @see: enumAlign
*/
constexpr unsigned align_g(enumTypeNumber eTypeNumber)
{
   switch( eTypeNumber )
   {
   case eTypeNumberUnknown : return 0;    

   case eTypeNumberBool : 
   case eTypeNumberInt8 : 
   case eTypeNumberUInt8 :
   case eTypeNumberInt16 : 
   case eTypeNumberUInt16 :
   case eTypeNumberInt32 : 
   case eTypeNumberUInt32 : 
   case eTypeNumberInt64 : 
   case eTypeNumberUInt64 : 
   case eTypeNumberFloat : 
   case eTypeNumberDouble : 
   case eTypeNumberPointer : 
   case eTypeNumberGuid : return (unsigned)enumAlignRight;

   case eTypeNumberString : 
   case eTypeNumberUtf8String : 
   case eTypeNumberWString : 
   case eTypeNumberUtf32String : 
   case eTypeNumberBinary : 
   case eTypeNumberJson : 
   case eTypeNumberXml : 
   case eTypeNumberVoid : return 0;       

   case eTypeNumberBit : 
   case eTypeNumberInt128 : 
   case eTypeNumberUInt128 : return (unsigned)enumAlignRight;
   case eTypeNumberHex : return 0;        
   case eTypeNumberBase32 : return 0;     
   case eTypeNumberDateTime : return (unsigned)enumAlignRight;
   case eTypeNumberDate : return (unsigned)enumAlignRight;
   case eTypeNumberTime : return (unsigned)enumAlignRight;
   case eTypeNumberNumeric : return (unsigned)enumAlignRight;
   case eTypeNumberDecimal : return (unsigned)enumAlignRight;
   case eTypeNumberUuidString : return (unsigned)enumAlignRight;
   default: return 0;
   }
}

/// How to align type when printed as text
inline unsigned align_g( unsigned uType ) { return align_g( enumTypeNumber(uType & 0xFF) ); }


// ## helpers for templates

// ### std::list 

// Default case: any type T is not considered a list, hence false
template <typename T>
struct is_list : std::false_type {};
// Specialization for std::list: this type is indeed a list, so true
template <typename T, typename Alloc>
struct is_list<std::list<T, Alloc>> : std::true_type {};

// ### std::vector

// Default case: any type T is not considered a vector, hence false
template <typename T>
struct is_vector : std::false_type {};
// Specialization for std::vector: this type is indeed a vector, so true
template <typename T, typename Alloc>
struct is_vector<std::vector<T, Alloc>> : std::true_type {};

// ### std::variant
 
// Default case: any type T is not considered a variant, hence false
template <typename T>
struct is_variant : std::false_type {};
// Specialization for std::variant: this type is indeed a variant, so true
template <typename... Types>
struct is_variant<std::variant<Types...>> : std::true_type {};


// ### concepts for gd types

/// Concept to check if type is a arguments type, which is used to mark types that can be used as arguments in functions
/// Sample: `field* add( is_arguments auto const& arguments_ );`
template<typename TYPE>
concept is_arguments = requires { typename TYPE::tag_is_arguments; };

/*-----------------------------------------*/ /**
 * \brief wrapper used to uuid value
 */
struct uuid
{
   uuid() { for( size_t i = 0; i < 16; i++ ) { m_puData[i] = 0; } }
   explicit uuid( const uint8_t* pbData ) { for( size_t i = 0; i < 16; i++ ) { m_puData[i] = pbData[i]; } }
   uuid( std::span<uint8_t> data_ )       { assert( data_.size() >= 16 ); memcpy( m_puData, data_.data(), 16 ); }
   uuid( std::span<const uint8_t> data_ ) { assert( data_.size() >= 16 ); memcpy( m_puData, data_.data(), 16 ); }

   bool operator==( const uuid& o ) const { return memcmp( m_puData, o.m_puData, 16 ) == 0; }

   uuid& operator=( const uuid& o ) { for( size_t i = 0; i < 16; i++ ) { m_puData[i] = o.m_puData[i]; } return *this; }
   uuid& operator=( const uint8_t* pbData ) { for( size_t i = 0; i < 16; i++ ) { m_puData[i] = pbData[i]; } return *this; }
   uuid& operator=( std::span<uint8_t> data_ ) { assert( data_.size() >= 16 ); memcpy( m_puData, data_.data(), 16 ); return *this; }
   uuid& operator=( std::span<const uint8_t> data_ ) { assert( data_.size() >= 16 ); memcpy( m_puData, data_.data(), 16 ); return *this; }
   
   operator uint8_t*() { return m_puData; }
   operator const uint8_t*() const { return m_puData; }
   operator std::span<uint8_t>()             { return std::span<uint8_t>( m_puData, 16 ); }
   operator std::span<const uint8_t>() const { return std::span<const uint8_t>( m_puData, 16 ); }

   const uint8_t* data() const { return (const uint8_t*)m_puData; }
   size_t length() const { return 16; }

   uint8_t m_puData[16];
};

/// Generate a new UUID (version 4, random)
uuid uuid_generate_g();
void from_string_g( const std::string_view& stringHex, std::span<uint8_t> spanBinary, tag_hex );
uuid from_string_g( std::string_view stringUuid, tag_uuid );

/*-----------------------------------------*/ /**
 * \brief wrapper used to set binary value
 */
struct binary
{
   binary( const uint8_t* pbData, size_t uLength ) : m_puData(pbData), m_uLength(uLength) {}
   const binary& operator=( binary& o ) { m_puData = o.m_puData; m_uLength = o.m_uLength; return *this; }
   
   bool operator==( const binary& o ) const { return length() == o.length() && memcmp( m_puData, o.m_puData, m_uLength ) == 0; }
   
   operator const uint8_t*() const { return m_puData; }

   const uint8_t* data() const { return m_puData; }
   size_t length() const { return m_uLength; }
   size_t size() const { return m_uLength; }

   const uint8_t* m_puData;
   size_t m_uLength;
};


// ============================================================================
// =================================================================== CONCEPTS
// ============================================================================

/// Concept to constrain template to RangeContainers with trivially copyable elements
template<typename CONTAINER>
concept concept_ArrayContainer = requires(const CONTAINER & container_) {
   { container_.data() } -> std::convertible_to<const typename CONTAINER::value_type*>;
   { container_.size() } -> std::convertible_to<std::size_t>;
   std::is_trivially_copyable_v<typename CONTAINER::value_type>;
} && (!std::is_same_v<std::remove_cv_t<CONTAINER>, std::string> && !std::is_same_v<std::remove_cv_t<CONTAINER>, std::wstring>);


#if defined(__clang__)
   #pragma clang diagnostic pop
#elif defined(__GNUC__)
   #pragma GCC diagnostic pop
#elif defined(_MSC_VER)
   #pragma warning(pop)
#endif


_GD_TYPES_END
