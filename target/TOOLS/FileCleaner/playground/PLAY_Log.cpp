#include "gd/gd_arguments.h"
#include "gd/gd_arguments_shared.h"

#include "gd/log/gd_log_basic.h"

#include "catch2/catch_amalgamated.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

TEST_CASE("[log] basic logger fatal accepts fatal only", "[log]")
{
   gd::log::basic_logger<gd::log::severity::fatal> loggerBasic;

   static_assert( !loggerBasic.is_enabled_s<gd::log::severity::verbose>() );
   static_assert( !loggerBasic.is_enabled_s<gd::log::severity::debug>() );
   static_assert( !loggerBasic.is_enabled_s<gd::log::severity::information>() );
   static_assert( !loggerBasic.is_enabled_s<gd::log::severity::warning>() );
   static_assert( !loggerBasic.is_enabled_s<gd::log::severity::error>() );
   static_assert( loggerBasic.is_enabled_s<gd::log::severity::fatal>() );

   loggerBasic.log<gd::log::severity::verbose>() << "verbose";
   loggerBasic.log<gd::log::severity::debug>() << "debug";
   loggerBasic.log<gd::log::severity::information>() << "information";
   loggerBasic.log<gd::log::severity::warning>() << "warning";
   loggerBasic.log<gd::log::severity::error>() << "error";
   loggerBasic.log<gd::log::severity::fatal>() << "fatal";

   REQUIRE( loggerBasic.size() == 1 );
}

TEST_CASE("[log] basic logger debug accepts debug through fatal", "[log]")
{
   gd::log::basic_logger<gd::log::severity::debug> loggerBasic;

   static_assert( !loggerBasic.is_enabled_s<gd::log::severity::verbose>() );
   static_assert( loggerBasic.is_enabled_s<gd::log::severity::debug>() );
   static_assert( loggerBasic.is_enabled_s<gd::log::severity::information>() );
   static_assert( loggerBasic.is_enabled_s<gd::log::severity::warning>() );
   static_assert( loggerBasic.is_enabled_s<gd::log::severity::error>() );
   static_assert( loggerBasic.is_enabled_s<gd::log::severity::fatal>() );

   loggerBasic.log<gd::log::severity::verbose>() << "filtered";
   loggerBasic.log<gd::log::severity::debug>() << "debug";
   loggerBasic.log<gd::log::severity::fatal>() << "fatal";

   REQUIRE( loggerBasic.size() == 2 );
}

TEST_CASE("[log] basic logger severity threshold and fields", "[log]")
{
   gd::log::basic_logger<gd::log::severity::warning> loggerBasic;

   static_assert( !loggerBasic.is_enabled_s<gd::log::severity::verbose>() );
   static_assert( !loggerBasic.is_enabled_s<gd::log::severity::information>() );
   static_assert( loggerBasic.is_enabled_s<gd::log::severity::warning>() );
   static_assert( loggerBasic.is_enabled_s<gd::log::severity::error>() );

   loggerBasic.log<gd::log::severity::information>() << "filtered";
   loggerBasic.log<gd::log::severity::warning>().field("name", std::string{"host"}) << 42;

   REQUIRE( loggerBasic.size() == 1 );
}

TEST_CASE("[log] basic logger heap growth dump and auto dump", "[log]")
{
   gd::log::basic_logger<gd::log::severity::verbose> loggerBasic;

   unsigned uCallbackCount = 0;
   loggerBasic.set_callback([&uCallbackCount](const gd::argument::arguments& argumentsMessage)
   {
      REQUIRE( argumentsMessage.empty() == false );
      uCallbackCount++;
   });

   loggerBasic.log<gd::log::severity::fatal>() << std::string(300, 'x');
   REQUIRE( loggerBasic.size() == 1 );
   REQUIRE( loggerBasic.dump() == 1 );
   REQUIRE( uCallbackCount == 1 );
   REQUIRE( loggerBasic.empty() );

   loggerBasic.set_dump_interval(1);
   loggerBasic.log<gd::log::severity::fatal>() << "dump immediately";
   REQUIRE( uCallbackCount == 2 );
   REQUIRE( loggerBasic.empty() );
}

TEST_CASE("[log] basic logger terminal callback manual dump", "[log]")
{
   gd::log::basic_logger<gd::log::severity::debug> loggerBasic;

   loggerBasic.set_callback([](const gd::argument::arguments& argumentsMessage)
   {
      std::cout << "[basic log] " << argumentsMessage.print() << '\n';
   });

   loggerBasic.log<gd::log::severity::verbose>() << "not printed";
   loggerBasic.log<gd::log::severity::debug>() << "debug message" << 10;
   loggerBasic.log<gd::log::severity::warning>().field("action", std::string{"write"}) << "warning message";
   loggerBasic.log<gd::log::severity::fatal>().field("exitCode", 1) << "fatal message";

   REQUIRE( loggerBasic.size() == 3 );
   REQUIRE( loggerBasic.dump() == 3 );
   REQUIRE( loggerBasic.empty() );
}

TEST_CASE("[log] basic logger terminal callback automatic dump", "[log]")
{
   gd::log::basic_logger<gd::log::severity::information> loggerBasic;

   loggerBasic.set_callback([](const gd::argument::arguments& argumentsMessage)
   {
      std::cout << "[auto dump] " << argumentsMessage.print() << '\n';
   });
   loggerBasic.set_dump_interval(1);

   loggerBasic.log<gd::log::severity::debug>() << "filtered";
   REQUIRE( loggerBasic.empty() );

   loggerBasic.log<gd::log::severity::information>().field("phase", std::string{"start"}) << "information message";
   REQUIRE( loggerBasic.empty() );

   loggerBasic.log<gd::log::severity::error>() << "error message" << true;
   REQUIRE( loggerBasic.empty() );
}

TEST_CASE("[log] basic logger can be fully disabled", "[log]")
{
   gd::log::basic_logger<gd::log::severity::fatal, false> loggerDisabled;

   static_assert( !loggerDisabled.is_enabled_s<gd::log::severity::fatal>() );

   loggerDisabled.log<gd::log::severity::fatal>() << "disabled";

   REQUIRE( loggerDisabled.size() == 0 );
   REQUIRE( loggerDisabled.empty() );
   REQUIRE( loggerDisabled.dump() == 0 );
}

TEST_CASE("[log] basic logger callbacks throwing do not terminate from destructors", "[log]")
{
   gd::log::basic_logger<gd::log::severity::verbose, true, true> loggerThreadSafe;
   loggerThreadSafe.set_dump_interval(1);
   loggerThreadSafe.set_callback([](const gd::argument::arguments&)
   {
      throw std::runtime_error("callback failure");
   });

   REQUIRE_NOTHROW(loggerThreadSafe.log<gd::log::severity::error>() << "throwing callback");
}

TEST_CASE("[log] basic logger destructor dumps retained messages", "[log]")
{
   unsigned uCallbackCount = 0;

   {
      gd::log::basic_logger<gd::log::severity::verbose, true, true> loggerThreadSafe;
      loggerThreadSafe.set_callback([&uCallbackCount](const gd::argument::arguments&)
      {
         uCallbackCount++;
      });

      loggerThreadSafe.log<gd::log::severity::error>() << "first";
      loggerThreadSafe.log<gd::log::severity::warning>() << "second";
   }

   REQUIRE( uCallbackCount == 2 );
}

TEST_CASE("[log] basic logger dump prevents callback re-entry", "[log]")
{
   gd::log::basic_logger<gd::log::severity::verbose, true, true> loggerThreadSafe;

   for( unsigned uMessageIndex = 0; uMessageIndex < 5; uMessageIndex++ )
   {
      loggerThreadSafe.log<gd::log::severity::error>() << uMessageIndex;
   }

   unsigned uCallbackCount = 0;
   loggerThreadSafe.set_callback([&loggerThreadSafe, &uCallbackCount](const gd::argument::arguments&)
   {
      uCallbackCount++;
      loggerThreadSafe.log<gd::log::severity::warning>() << "callback-log";
      REQUIRE( loggerThreadSafe.dump() == 0 );
   });

   REQUIRE( loggerThreadSafe.dump() == 5 );
   REQUIRE( uCallbackCount == 5 );
   REQUIRE( loggerThreadSafe.size() == 5 );
}

TEST_CASE("[log] basic logger thread-safe mode supports concurrent logging", "[log]")
{
   gd::log::basic_logger<gd::log::severity::verbose, true, true> loggerThreadSafe;

   constexpr unsigned uThreadCount = 4;
   constexpr unsigned uMessageCountPerThread = 64;

   std::vector<std::thread> vectorThread;
   vectorThread.reserve(uThreadCount);

   for( unsigned uThreadIndex = 0; uThreadIndex < uThreadCount; uThreadIndex++ )
   {
      vectorThread.emplace_back([&loggerThreadSafe]()
      {
         for( unsigned uMessageIndex = 0; uMessageIndex < uMessageCountPerThread; uMessageIndex++ )
         {
            loggerThreadSafe.log<gd::log::severity::error>() << "thread-safe" << uMessageIndex;
         }
      });
   }

   for( std::thread& threadWorker : vectorThread )
   {
      threadWorker.join();
   }

   REQUIRE( loggerThreadSafe.size() == (uThreadCount * uMessageCountPerThread) );
}

TEST_CASE("[log] runtime severity enum assignment", "[log]")
{
   gd::log::basic_logger<gd::log::severity::debug> loggerBasic;

   loggerBasic[gd::log::severity::warning] = "something";

   REQUIRE(loggerBasic.size() == 1);
   REQUIRE(loggerBasic.messages()[0]["severity"].as_uint() == static_cast<unsigned>(gd::log::severity::warning));
}

TEST_CASE("[log] runtime severity enum stream", "[log]")
{
   gd::log::basic_logger<gd::log::severity::verbose> loggerBasic;

   loggerBasic[gd::log::severity::warning] << "warning message" << 10;

   REQUIRE(loggerBasic.size() == 1);
   REQUIRE(loggerBasic.messages()[0]["severity"].as_uint() == static_cast<unsigned>(gd::log::severity::warning));
}

TEST_CASE("[log] severity convenience methods", "[log]")
{
   gd::log::basic_logger<gd::log::severity::verbose> loggerBasic;

   loggerBasic.verbose() << "verbose message";
   loggerBasic.debug() << "debug message";
   loggerBasic.information() << "information message";
   loggerBasic.warning().field("action", "write") << "retry";
   loggerBasic.error()("action", "write") << "failed", 42, "retry";
   loggerBasic.error() += "addition assignment";
   loggerBasic.error().fields("action", "write", "retry", 3) << "failed";
   loggerBasic.error().fields({"action", "write"}) << "pair failed";
   loggerBasic.error().fields({"action", "write"}, {"retry", 3}) << "pairs failed";
   loggerBasic.fatal() << "fatal message";

   REQUIRE(loggerBasic.size() == 10);
   REQUIRE(loggerBasic.messages()[3]["action"].as_string() == "write");
   REQUIRE(loggerBasic.messages()[4]["action"].as_string() == "write");
   REQUIRE(loggerBasic.messages()[4]["severity"].as_uint() == static_cast<unsigned>(gd::log::severity::error));
   REQUIRE(loggerBasic.messages()[6]["action"].as_string() == "write");
   REQUIRE(loggerBasic.messages()[6]["retry"].as_uint() == 3);
   REQUIRE(loggerBasic.messages()[7]["action"].as_string() == "write");
   REQUIRE(loggerBasic.messages()[8]["action"].as_string() == "write");
   REQUIRE(loggerBasic.messages()[8]["retry"].as_uint() == 3);
}

TEST_CASE("[log] compile-time severity comma stream", "[log]")
{
   gd::log::basic_logger<gd::log::severity::verbose> loggerBasic;

   loggerBasic.log<gd::log::severity::error>()("action", "write") << "failed", 42, "retry";
   loggerBasic.log<gd::log::severity::error>() += "addition assignment";
   loggerBasic.log<gd::log::severity::error>().fields("action", "write", "retry", 3) << "failed";
   loggerBasic.log<gd::log::severity::error>().fields({"action", "write"}, {"retry", 3}) << "pairs failed";

   REQUIRE(loggerBasic.size() == 4);
   REQUIRE(loggerBasic.messages()[0]["severity"].as_uint() == static_cast<unsigned>(gd::log::severity::error));
   REQUIRE(loggerBasic.messages()[1][1u].as_string() == "addition assignment");
   REQUIRE(loggerBasic.messages()[2]["action"].as_string() == "write");
   REQUIRE(loggerBasic.messages()[2]["retry"].as_uint() == 3);
   REQUIRE(loggerBasic.messages()[3]["action"].as_string() == "write");
   REQUIRE(loggerBasic.messages()[3]["retry"].as_uint() == 3);
}

TEST_CASE("[log] runtime severity string stream", "[log]")
{
   gd::log::basic_logger<gd::log::severity::debug> loggerBasic;

   loggerBasic.set_callback([](const gd::argument::arguments& argumentsMessage)
   {
      std::cout << argumentsMessage.print() << '\n';
   });

   loggerBasic["WARNING"] << "warning message" << 10;

   REQUIRE(loggerBasic.size() == 1);
   REQUIRE(loggerBasic.messages()[0]["severity"].as_uint() == static_cast<unsigned>(gd::log::severity::warning));
   REQUIRE(loggerBasic.dump() == 1);
}

TEST_CASE("[log] standalone arguments send", "[log]")
{
   gd::log::basic_logger<gd::log::severity::warning> loggerBasic;

   gd::argument::arguments argumentsMessage;
   argumentsMessage.append("action", "write");
   argumentsMessage.append("failed");

   loggerBasic.send(gd::log::severity::debug, argumentsMessage);
   loggerBasic.send(gd::log::severity::error, argumentsMessage);

   REQUIRE(loggerBasic.size() == 1);
   REQUIRE(loggerBasic.messages()[0]["severity"].as_uint() == static_cast<unsigned>(gd::log::severity::error));
   REQUIRE(loggerBasic.messages()[0]["action"].as_string() == "write");
}

TEST_CASE("[log] runtime severity threshold", "[log]")
{
   gd::log::basic_logger<gd::log::severity::warning> loggerBasic;

   loggerBasic["DEBUG"] << "not retained";
   loggerBasic["WARNING"] << "retained";
   loggerBasic["WARNING"] << 55;

   REQUIRE(loggerBasic.size() == 2);
}

TEST_CASE("[log] runtime severity primitive values print", "[log]")
{
   gd::log::basic_logger<gd::log::severity::verbose> loggerBasic;

   loggerBasic.set_callback([](const gd::argument::arguments& argumentsMessage)
   {
      std::cout << argumentsMessage.print() << '\n';
   });

   loggerBasic[gd::log::severity::warning]
      .field("name", std::string{"primitive-types"})
      << true
      << false
      << static_cast<char>('A')
      << static_cast<signed char>(-12)
      << static_cast<unsigned char>(250)
      << static_cast<short>(-1234)
      << static_cast<unsigned short>(54321)
      << static_cast<int>(-123456)
      << static_cast<unsigned>(123456)
      << static_cast<long>(-987654321)
      << static_cast<long long>(-9876543210LL)
      << static_cast<unsigned long long>(9876543210ULL)
      << 1.25f
      << 123.456
      << std::string{"string-value"};

   REQUIRE(loggerBasic.size() == 1);
   REQUIRE(loggerBasic.messages()[0]["severity"].as_uint() ==
      static_cast<unsigned>(gd::log::severity::warning));
   REQUIRE(loggerBasic.dump() == 1);
}

TEST_CASE("[log] basic logger prints every severity in a distinct color", "[log]")
{
   gd::log::basic_logger<gd::log::severity::verbose, true, true> loggerThreadSafe;

   loggerThreadSafe.set_callback([](const gd::argument::arguments& argumentsMessage)
   {
      const unsigned uSeverity = argumentsMessage["severity"].as_uint();
      const gd::log::severity eSeverity = static_cast<gd::log::severity>(uSeverity);

      const char* szColor = "\x1b[0m";
      switch( eSeverity )
      {
      case gd::log::severity::verbose:     szColor = "\x1b[90m"; break;
      case gd::log::severity::debug:       szColor = "\x1b[36m"; break;
      case gd::log::severity::information: szColor = "\x1b[32m"; break;
      case gd::log::severity::warning:     szColor = "\x1b[33m"; break;
      case gd::log::severity::error:       szColor = "\x1b[31m"; break;
      case gd::log::severity::fatal:       szColor = "\x1b[35m"; break;
      }

      std::cout << szColor
                << "[" << gd::log::severity_name_g(eSeverity) << "] "
                << argumentsMessage.print()
                << "\x1b[0m\n";
   });

   for( unsigned uMessageIndex = 0; uMessageIndex < 3; uMessageIndex++ )
   {
      loggerThreadSafe.log<gd::log::severity::verbose>()
         .field("sample", uMessageIndex) << "verbose detail";
      loggerThreadSafe.log<gd::log::severity::debug>()
         .field("sample", uMessageIndex) << "debug detail";
      loggerThreadSafe.log<gd::log::severity::information>()
         .field("sample", uMessageIndex) << "operational detail";
      loggerThreadSafe.log<gd::log::severity::warning>()
         .field("sample", uMessageIndex) << "potential problem";
      loggerThreadSafe.log<gd::log::severity::error>()
         .field("sample", uMessageIndex) << "operation failed";
      loggerThreadSafe.log<gd::log::severity::fatal>()
         .field("sample", uMessageIndex) << "process cannot continue";
   }

   REQUIRE( loggerThreadSafe.size() == 18 );
   REQUIRE( loggerThreadSafe.dump() == 18 );
   REQUIRE( loggerThreadSafe.empty() );
}
