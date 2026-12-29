#include <iostream>
#include <thread>

#include "gd/console/gd_console_style.h"

#include "Application.h"

#include "main.h"

#include <fstream>

#if defined(_WIN32) && defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>

namespace
{
   struct win32_leak_check_
   {
      win32_leak_check_()
      {
         //const int iDebugFlags = _CrtSetDbgFlag( _CRTDBG_REPORT_FLAG );
         const int iDebugFlags = _CrtSetDbgFlag(_CRTDBG_REPORT_FLAG| _CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF );
         _CrtSetDbgFlag(iDebugFlags | _CRTDBG_ALLOC_MEM_DF);
         //_CrtSetBreakAlloc( 3221 );
      }
   };

   win32_leak_check_ win32leakcheck_g;
}
#endif


/** ---------------------------------------------------------------------------
 * Main entry point for the FileCleaner command line application.
 *
 * @param iArgumentCount The number of command line arguments.
 * @param ppbszArgument An array of command line arguments.
 * @return The exit code of the application.
 */
int main(int iArgumentCount, char** ppbszArgument)
{
   using namespace gd::console;

   try
   {
      // ## Initialize application and configure to get the server running
      std::unique_ptr< CApplication > papplication_ = std::make_unique<CApplication>();
      papplication_g = papplication_.get();


      auto result_ =  papplication_->Main( iArgumentCount, ppbszArgument, nullptr );
      if( result_.first == false ) { std::cout << to_color( enumColor::eColorRed1 ) << "\nERROR: " << result_.second << "\n"; } // @TAG #error


      std::string stringError = papplication_g->ERROR_Report();
      if( stringError.empty() == false )
      {
         std::cout << "\n\nFound internal errors: " << stringError << "\n";
      }

      if( papplication_g->IsStateWork() == true )
      {
         // Wait until application is idle, in loop we check the flag until idle is set
         while( papplication_g->IsStateWork() == true )
         {
            // Optionally, sleep to avoid busy-waiting, this will lower the cpu work
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
         }
			                                                                                                LOG_DEBUG_RAW("Application exit wait loop");
      }

      papplication_->Exit();
      papplication_.reset();
   }
   catch( const std::exception& e_ )
   {
      std::cout << to_color( enumColor::eColorRed1 ) << "\n\nError: " << e_.what() << "\n";        assert(false);
   }
   catch( const std::string& s_ )
   {
      std::cout << to_color( enumColor::eColorRed1 ) << "\n\nError: " << s_ << "\n";               assert(false);
   }
   catch( const char* p_ )
   {
      std::cout << to_color( enumColor::eColorRed1 ) << "\n\nError: " << p_ << "\n";               assert(false);
   }
   catch( ... )
   {
      std::cout << to_color( enumColor::eColorRed1 ) << "\n\nError: Unknown exception\n";          assert(false);
   }

   std::cout << to_color_reset() << std::endl;

#if defined(_WIN32) && defined(_MSC_VER) && defined(_DEBUG)
   _CrtDumpMemoryLeaks();
#endif

   return 0;
}
