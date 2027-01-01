cmake_minimum_required(VERSION 3.10)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(include_external)

message( STATUS )
message( STATUS "# ----- ------------------------------------------------------" )
message( STATUS "# ----- FileCleaner PLAYGROUND" )
message( STATUS )

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
   #set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fsanitize=address")
   #set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address")
endif()


#[[
======================== PLAY Code executables ================================
INFO: Add your test executables as you want when new functionality are added.
Code here is not that important, do not depend on that the code you write in
playground will be kept. It could be deleted by any in the team.

Playcode is just for development, to improve the quality of code added later to
production. To simplify working with new or modified code because it sometimes
is hard to work in production code doing new stuff.

TEMPLATE: Sample template to add executable where you can do development.
```
set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_YourPlayCodeExecutableName")
   add_executable(${TEST_NAME_} ${source_all} "PLAY_File1.cpp" "PLAY_File2.cpp" "PLAY_File3.cpp"  ${GD_SOURCES_ALL} ${external_catch2} 
      "${TEST_NAME_}.cpp" 
   )
   target_link_libraries(${TEST_NAME_} ${CMAKE_DL_LIBS})
   target_include_directories(${TEST_NAME_} PRIVATE ${directories_default_test})
   target_compile_definitions(${TEST_NAME_} PUBLIC MACRO_NAME)
endif()
```
]]

# -- playground source code
set(SOURCE_PLAYGROUND_ "main.h" "main.cpp")
set(TARGET_PLAYGROUND_ ${TARGET_FILES_})                                      # TARGET_FILES_ is from ../CMakeLists.txt
list(FILTER TARGET_PLAYGROUND_ EXCLUDE REGEX ".*main.*")                      # Exclude any file with 'main' in its name
# message("Filtered list: ${TARGET_PLAYGROUND_}")

set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_convert_file")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${external_pugixml}
      ${TARGET_PLAYGROUND_}   
      ${TARGET_SOURCE_FILES_}
      ${SOURCE_PLAYGROUND_}
   
   
   "main.cpp" ${GD_SOURCES_ALL_core} ${external_catch2} ${external_sqlite}
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/source)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
   target_compile_definitions(${TEST_NAME_} PRIVATE GD_DATABASE_SQLITE_USE)
endif()

set( USE_TEST_ OFF )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_read_file")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} 
      ${SOURCE_PLAYGROUND_}
   
   
   "main.cpp" ${GD_SOURCES_ALL_core} ${external_catch2} 
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/source)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
endif()


set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_test")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${external_pugixml} ${external_sqlite} ${external_catch2}
      ${TARGET_PLAYGROUND_}   
      ${TARGET_SOURCE_FILES_}
      ${SOURCE_PLAYGROUND_}
      "main.cpp" ${GD_SOURCES_ALL_core} ${external_catch2} ${external_sqlite}
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/source)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
   target_compile_definitions(${TEST_NAME_} PRIVATE GD_DATABASE_SQLITE_USE)
endif()

set( USE_TEST_ ON )
if( USE_TEST_ )
   set(LIBSSH2_LIB "${CMAKE_SOURCE_DIR}/external/libssh2/lib/libssh2.lib")    # Add this before target_link_libraries for your target

   message( STATUS "Using LIBSSH2_LIB: ${LIBSSH2_LIB}" )

   set(TEST_NAME_ "PLAY_ssh")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${external_pugixml} ${external_sqlite} ${external_catch2}
      ${TARGET_PLAYGROUND_}   
      ${TARGET_SOURCE_FILES_}
      ${SOURCE_PLAYGROUND_}
   
   
   "main.cpp"  
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/source)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
   target_compile_definitions(${TEST_NAME_} PRIVATE GD_DATABASE_SQLITE_USE)
   target_link_libraries(${TEST_NAME_} ${LIBSSH2_LIB})

   target_compile_definitions(${TEST_NAME_} PRIVATE _WIN32_WINNT=0x0601)
endif()


set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_pugixml")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${external_pugixml} ${external_sqlite}
      ${TARGET_PLAYGROUND_}   
      ${TARGET_SOURCE_FILES_}
      ${SOURCE_PLAYGROUND_}
   
   
   "main.cpp" ${external_catch2} 
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/source)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
   target_compile_definitions(${TEST_NAME_} PRIVATE GD_DATABASE_SQLITE_USE)
endif()


set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_rowcounter")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${external_catch2}
      ${SOURCE_PLAYGROUND_}
   
   
      "main.cpp"  
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
endif()

set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_dir")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${external_pugixml} ${external_sqlite} ${external_catch2}
      ${TARGET_PLAYGROUND_}   
      ${TARGET_SOURCE_FILES_}
      ${SOURCE_PLAYGROUND_}
   
   
      "main.cpp"  
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/source)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
   target_compile_definitions(${TEST_NAME_} PRIVATE GD_DATABASE_SQLITE_USE)
endif()

set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_ignore")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${external_pugixml} ${external_sqlite} ${external_catch2}
      ${TARGET_PLAYGROUND_}   
      ${TARGET_SOURCE_FILES_}
      ${SOURCE_PLAYGROUND_}
   
   
      "main.cpp"  
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/source)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
   target_compile_definitions(${TEST_NAME_} PRIVATE GD_DATABASE_SQLITE_USE)
endif()


set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_jinja")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${SOURCE_PLAYGROUND_}

      "main.cpp" ${external_gd_core} ${external_catch2}
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
endif()


set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_Log")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} 
      ${SOURCE_PLAYGROUND_}
   
   
   "main.cpp" ${external_gd_core} ${external_catch2} 
   "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/source)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
endif()


set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_table")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} 
      ${SOURCE_PLAYGROUND_}
   
   
   "main.cpp" ${external_gd_core} ${external_catch2} 
   "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/source)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
endif()

set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_table-storage")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL}
      ${SOURCE_PLAYGROUND_}
      "main.cpp" ${external_gd_core} ${external_catch2}
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/source)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
endif()

set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_folder")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} 
      ${SOURCE_PLAYGROUND_}
   
   
   "main.cpp" ${external_gd_core} ${external_catch2} 
   "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/source)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
endif()


set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_strstr")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${SOURCE_PLAYGROUND_}
   
   "main.cpp" ${external_gd_core} ${external_catch2} 
   "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
endif()

set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_arguments")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${SOURCE_PLAYGROUND_}
   
   "main.cpp" ${external_gd_core} ${external_catch2} 
   "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
endif()

set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_preprocessor")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${SOURCE_PLAYGROUND_}

      "main.cpp" ${external_gd_core} ${external_catch2}
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)
endif()

set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_benchmark")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${SOURCE_PLAYGROUND_}

      "main.cpp" ${external_gd_core} ${external_catch2}
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)

   if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
      if(MSVC)
         target_compile_options(${TEST_NAME_} PRIVATE
            $<$<CONFIG:Release>:/O2>
            $<$<CONFIG:Release>:/Oy>
            $<$<CONFIG:Release>:/DNDEBUG>
            $<$<CONFIG:Release>:/clang:-Ofast>
            $<$<CONFIG:Release>:/clang:-ffast-math>
            $<$<CONFIG:Release>:/clang:-funroll-loops>
            $<$<CONFIG:Release>:/clang:-fvectorize>
            $<$<CONFIG:Release>:/clang:-fslp-vectorize>
            $<$<CONFIG:Release>:/clang:-march=native>
            $<$<CONFIG:Release>:/clang:-flto>
         )

         target_link_options(${TEST_NAME_} PRIVATE
            $<$<CONFIG:Release>:/LTCG>
            $<$<CONFIG:Release>:/OPT:REF>
            $<$<CONFIG:Release>:/OPT:ICF>
            $<$<CONFIG:Release>:/INCREMENTAL:NO>
         )
      else()
         target_compile_options(${TEST_NAME_} PRIVATE
            $<$<CONFIG:Release>:-Ofast>
            $<$<CONFIG:Release>:-ffast-math>
            $<$<CONFIG:Release>:-funroll-loops>
            $<$<CONFIG:Release>:-fvectorize>
            $<$<CONFIG:Release>:-fslp-vectorize>
            $<$<CONFIG:Release>:-march=native>
            $<$<CONFIG:Release>:-fomit-frame-pointer>
            $<$<CONFIG:Release>:-flto>
            $<$<CONFIG:Release>:-DNDEBUG>
         )

         target_link_options(${TEST_NAME_} PRIVATE
            $<$<CONFIG:Release>:-flto>
         )
      endif()
   elseif(MSVC)
      target_compile_options(${TEST_NAME_} PRIVATE
         $<$<CONFIG:Release>:/O2>
         $<$<CONFIG:Release>:/Oi>
         $<$<CONFIG:Release>:/Ot>
         $<$<CONFIG:Release>:/Ob2>
         $<$<CONFIG:Release>:/Oy>
         $<$<CONFIG:Release>:/GL>
         $<$<CONFIG:Release>:/Gy>
         $<$<CONFIG:Release>:/fp:fast>
         $<$<CONFIG:Release>:/DNDEBUG>
      )

      target_link_options(${TEST_NAME_} PRIVATE
         $<$<CONFIG:Release>:/LTCG>
         $<$<CONFIG:Release>:/OPT:REF>
         $<$<CONFIG:Release>:/OPT:ICF>
         $<$<CONFIG:Release>:/INCREMENTAL:NO>
      )
   endif()
endif()

set( USE_TEST_ ON )
if( USE_TEST_ )
   set(TEST_NAME_ "PLAY_BenchmarkLua_vs_GD")
   add_executable(${TEST_NAME_}
      ${GD_SOURCES_ALL} ${SOURCE_PLAYGROUND_}
      "main.cpp" ${external_gd_core} ${external_catch2} ${external_lua}
      "${TEST_NAME_}.cpp"
   )
   target_include_directories(${TEST_NAME_} PRIVATE ${CMAKE_SOURCE_DIR}/external)
   target_compile_definitions(${TEST_NAME_} PRIVATE CATCH_AMALGAMATED_CUSTOM_MAIN _CRT_SECURE_NO_WARNINGS)

   if(MSVC)
      target_compile_options(${TEST_NAME_} PRIVATE
         $<$<CONFIG:Release>:/O2>
         $<$<CONFIG:Release>:/Oi>
         $<$<CONFIG:Release>:/Ot>
         $<$<CONFIG:Release>:/Ob2>
         $<$<CONFIG:Release>:/Oy>
         $<$<CONFIG:Release>:/fp:fast>
         $<$<CONFIG:Release>:/DNDEBUG>
      )

      target_link_options(${TEST_NAME_} PRIVATE
         $<$<CONFIG:Release>:/LTCG>
         $<$<CONFIG:Release>:/OPT:REF>
         $<$<CONFIG:Release>:/OPT:ICF>
         $<$<CONFIG:Release>:/INCREMENTAL:NO>
      )
   endif()
endif()

