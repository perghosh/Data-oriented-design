#include "gd/gd_arguments.h"
#include "gd/gd_arguments_shared.h"

#include "gd/log/gd_log_basic.h"
#include "gd/log/gd_log_print.h"

#include "catch2/catch_amalgamated.hpp"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace
{
struct CLogText
{
   std::string to_string() const { return "custom text"; }
};

struct CLogNumber
{
   operator int() const { return 42; }
};

struct CStreamText
{
   int m_iValue;
};

std::ostream& operator<<(std::ostream& ostreamValue, const CStreamText& streamText)
{
   return ostreamValue << "stream " << streamText.m_iValue;
}
}

namespace gd::log
{
template<>
struct value_adapter<std::vector<std::string>>
{
   static std::string convert(const std::vector<std::string>& vectorString)
   {
      std::string stringResult;
      for( const std::string& stringValue : vectorString )
      {
         if( stringResult.empty() == false ) stringResult += ", ";
         stringResult += stringValue;
      }
      return stringResult;
   }
};
}

TEST_CASE("[log] custom types", "[log]")
{
   gd::log::basic_logger<gd::log::severity::fatal> loggerBasic;

   const std::vector<std::string> vectorString = { "first", "second" };
   loggerBasic.log<gd::log::severity::fatal>() << CLogText{} << CLogNumber{} << vectorString;
   loggerBasic.log<gd::log::severity::fatal>().field("text", CLogText{}).field("items", vectorString);

   REQUIRE( loggerBasic.size() == 2 );
   REQUIRE( loggerBasic.messages()[0][1].as_string() == "custom text" );
   REQUIRE( loggerBasic.messages()[0][2].as_int() == 42 );
   REQUIRE( loggerBasic.messages()[0][3].as_string() == "first, second" );
   REQUIRE( loggerBasic.messages()[1]["text"].as_string() == "custom text" );
   REQUIRE( loggerBasic.messages()[1]["items"].as_string() == "first, second" );
}


TEST_CASE("[log] ostringstream and stream operator values", "[log]")
{
   gd::log::basic_logger<> loggerBasic;
   std::ostringstream ostreamText;
   ostreamText << "buffer " << 42;

   loggerBasic.log<gd::log::severity::error>() << ostreamText;
   loggerBasic.log<gd::log::severity::error>() << CStreamText{7};
   loggerBasic.log<gd::log::severity::error>() << 5 << true;

   REQUIRE(loggerBasic.size() == 3);
   REQUIRE(loggerBasic.messages()[0][1].as_string() == "buffer 42");
   REQUIRE(loggerBasic.messages()[1][1].as_string() == "stream 7");
   REQUIRE(loggerBasic.messages()[2][1].is_number());
   REQUIRE(loggerBasic.messages()[2][2].is_bool());
}

TEST_CASE("[log] print and println use std::format syntax", "[log]")
{
   gd::log::basic_logger<> loggerBasic;

   loggerBasic.error().print("plain {{}}");
   loggerBasic.error().print("value {} {}", 42, "text");
   loggerBasic.error().print(gd::log::key("named"), "id {:03}", 7);
   loggerBasic.error().println("line {}", 1);
   loggerBasic.error().println(gd::log::key("line"), "x");

   REQUIRE(loggerBasic.size() == 5);
   REQUIRE(loggerBasic.messages()[0][1].as_string() == "plain {}");
   REQUIRE(loggerBasic.messages()[1][1].as_string() == "value 42 text");
   REQUIRE(loggerBasic.messages()[2]["named"].as_string() == "id 007");
   REQUIRE(loggerBasic.messages()[3][1].as_string() == "line 1\n");
   REQUIRE(loggerBasic.messages()[4]["line"].as_string() == "x\n");
}

TEST_CASE("[log] stream middle object", "[log]")
{
   gd::log::basic_logger<> loggerBasic;
   std::ostringstream ostreamText;
   ostreamText << "buffer " << 42;

   loggerBasic.log<gd::log::severity::error>() << gd::log::stream() << 1 << 2 << 3;
   loggerBasic.log<gd::log::severity::error>() << gd::log::stream() << ostreamText << ' ' << CStreamText{7};
   loggerBasic.error() << gd::log::stream("named") << "value " << 5;

   REQUIRE(loggerBasic.size() == 3);
   REQUIRE(loggerBasic.messages()[0][1].as_string() == "123");
   REQUIRE(loggerBasic.messages()[1][1].as_string() == "buffer 42 stream 7");
   REQUIRE(loggerBasic.messages()[2]["named"].as_string() == "value 5");
}

TEST_CASE("[log] stream middle object is removed when disabled", "[log]")
{
   gd::log::basic_logger<gd::log::severity::fatal> loggerBasic;

   loggerBasic.log<gd::log::severity::error>() << gd::log::stream() << 1 << 2;
   loggerBasic.log<gd::log::severity::error>().println("ignored {}", 1);
   REQUIRE(loggerBasic.size() == 0);
}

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

TEST_CASE("[log] named fields preserve boolean types", "[log]")
{
   using gd::log::severity;
   gd::log::basic_logger<> loggerBasic;

   loggerBasic.error().field("ok", true);
   loggerBasic.error().fields("ok", true, "count", 3);
   loggerBasic.log<severity::error>().field("ok", true);
   loggerBasic.log<severity::error>().fields("ok", false, "count", 3);

   REQUIRE( loggerBasic.size() == 4 );
   for( const auto& argumentsMessage : loggerBasic.messages() )
   {
      REQUIRE( argumentsMessage["ok"].is_bool() );
   }
   REQUIRE( loggerBasic.messages()[0]["ok"].as_bool() );
   REQUIRE( loggerBasic.messages()[1]["ok"].as_bool() );
   REQUIRE( loggerBasic.messages()[1]["count"].as_int() == 3 );
   REQUIRE( loggerBasic.messages()[2]["ok"].as_bool() );
   REQUIRE_FALSE( loggerBasic.messages()[3]["ok"].as_bool() );
   REQUIRE( loggerBasic.messages()[3]["count"].as_int() == 3 );
}

TEST_CASE("[log] builders copy temporary field names before commit", "[log]")
{
   using gd::log::severity;
   gd::log::basic_logger<> loggerBasic;

   const auto appendFields = [](auto&& message_)
   {
      message_.field(std::string{"temporary direct field name"}, 1);
      message_.fields(std::string{"temporary variadic field name"}, 2, std::string{"temporary second variadic field name"}, 3);
      message_.fields({std::string{"temporary single pair field name"}, 4});
      message_.fields({std::string{"temporary first pair field name"}, 5}, {std::string{"temporary second pair field name"}, 6});
      message_.commit();
   };

   appendFields(loggerBasic.error());
   appendFields(loggerBasic.log<severity::error>());

   REQUIRE( loggerBasic.size() == 2 );
   for( const auto& argumentsMessage : loggerBasic.messages() )
   {
      REQUIRE( argumentsMessage["temporary direct field name"].as_int() == 1 );
      REQUIRE( argumentsMessage["temporary variadic field name"].as_int() == 2 );
      REQUIRE( argumentsMessage["temporary second variadic field name"].as_int() == 3 );
      REQUIRE( argumentsMessage["temporary single pair field name"].as_int() == 4 );
      REQUIRE( argumentsMessage["temporary first pair field name"].as_int() == 5 );
      REQUIRE( argumentsMessage["temporary second pair field name"].as_int() == 6 );
   }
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
   std::ostringstream ostreamOutput;
   gd::log::terminal_options optionsTerminal;
   optionsTerminal.set_color_enabled(true);
   gd::log::basic_logger<gd::log::severity::verbose, true, true> loggerThreadSafe;
   loggerThreadSafe.set_callback(gd::log::terminal_callback_g(ostreamOutput, optionsTerminal));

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
   const auto stringOutput = ostreamOutput.str();
   std::cout << stringOutput << std::flush;
   REQUIRE( stringOutput.find("\x1b[90mverbose\x1b[0m") != std::string::npos );
   REQUIRE( stringOutput.find("\x1b[36mdebug\x1b[0m") != std::string::npos );
   REQUIRE( stringOutput.find("\x1b[32minformation\x1b[0m") != std::string::npos );
   REQUIRE( stringOutput.find("\x1b[33mwarning\x1b[0m") != std::string::npos );
   REQUIRE( stringOutput.find("\x1b[31merror\x1b[0m") != std::string::npos );
   REQUIRE( stringOutput.find("\x1b[35mfatal\x1b[0m") != std::string::npos );
}

TEST_CASE("[log] one-call logging filters and keeps typed arguments", "[log]")
{
   using gd::log::severity;
   gd::log::basic_logger<severity::warning> loggerBasic;
   loggerBasic.log<severity::debug>("filtered", 1);
   loggerBasic.log(severity::information, "filtered", 2);
   loggerBasic.log<severity::warning>("retry", true, 3);
   loggerBasic.log(severity::error, "failed", 4);

   REQUIRE( loggerBasic.size() == 2 );
   const auto& argumentsWarning = loggerBasic.messages()[0];
   auto itValue = argumentsWarning.cbegin();
   REQUIRE( itValue->as_uint() == static_cast<unsigned>(severity::warning) );
   REQUIRE( (++itValue)->as_string() == "retry" );
   REQUIRE( (++itValue)->is_bool() );
   REQUIRE( itValue->as_bool() );
   REQUIRE( (++itValue)->as_int() == 3 );
   REQUIRE( loggerBasic.messages()[1]["severity"].as_uint() == static_cast<unsigned>(severity::error) );
}

TEST_CASE("[log] terminal layout pads and clips severity independently of the payload", "[log]")
{
   using gd::log::severity;
   gd::log::basic_logger<> loggerBasic;
   loggerBasic.log(severity::error, "first\n\x1b[0m", 7);
   loggerBasic.log(severity::information, "second");

   gd::log::terminal_options optionsTerminal;
   optionsTerminal.set_severity_column(2);
   optionsTerminal.set_severity_width(6);
   optionsTerminal.set_message_gap(1);
   optionsTerminal.set_argument_separator(" | ");
   REQUIRE( gd::log::format_terminal_g(loggerBasic.messages()[0], optionsTerminal) == "  error  first\\n\\x1B[0m | 7" );
   REQUIRE( gd::log::format_terminal_g(loggerBasic.messages()[1], optionsTerminal) == "  inform second" );
   optionsTerminal.set_color_enabled(true);
   optionsTerminal.set_severity_color(severity::error, "\x1b[91m");
   REQUIRE( gd::log::format_terminal_g(loggerBasic.messages()[0], optionsTerminal) == "  \x1b[91merror\x1b[0m  first\\n\\x1B[0m | 7" );
}

TEST_CASE("[log] CSV preserves quotes and newlines and appends selected named columns", "[log]")
{
   using gd::log::severity;
   std::ostringstream ostreamOutput;
   gd::log::basic_logger<> loggerBasic;
   loggerBasic.warning() << "commas, quotes \" and\r\nnewlines";
   REQUIRE( gd::log::format_csv_g(loggerBasic.messages()[0]) == "warning,\"commas, quotes \"\" and\r\nnewlines\"" );
   loggerBasic.clear();

   gd::log::csv_options optionsCsv;
   optionsCsv.set_delimiter(';');
   optionsCsv.set_fields({ "path", "missing" });
   ostreamOutput << gd::log::csv_header_g(optionsCsv) << '\n';
   loggerBasic.set_callback(gd::log::csv_callback_g(ostreamOutput, optionsCsv));
   loggerBasic.error().field("path", "a;b") << "failed";
   REQUIRE( loggerBasic.dump() == 1 );
   REQUIRE( ostreamOutput.str() == "severity;message;path;missing\nerror;\"\"\"path\"\": a;b, failed\";\"a;b\";\n" );

   optionsCsv.set_delimiter('\n');
   REQUIRE_THROWS_AS( gd::log::csv_header_g(optionsCsv), std::invalid_argument );
}

TEST_CASE("[log] CSV dump prints header and records to the terminal", "[log]")
{
   using gd::log::severity;
   std::ostringstream ostreamOutput;
   gd::log::csv_options optionsCsv;
   optionsCsv.set_fields({ "service", "duration_ms", "missing" });

   ostreamOutput << gd::log::csv_header_g(optionsCsv) << '\n';
   gd::log::basic_logger<> loggerBasic;
   loggerBasic.set_callback(gd::log::csv_callback_g(ostreamOutput, optionsCsv));
   loggerBasic.information().field("service", "api").field("duration_ms", 42) << "request complete";
   loggerBasic.error().field("service", "worker").field("duration_ms", 815) << "job failed";

   REQUIRE( loggerBasic.size() == 2 );
   REQUIRE( loggerBasic.dump() == 2 );
   REQUIRE( loggerBasic.empty() );

   const auto stringOutput = ostreamOutput.str();
   std::cout << "\nCSV log dump:\n" << stringOutput << std::flush;
   REQUIRE( stringOutput.find("severity,message,service,duration_ms,missing") != std::string::npos );
   REQUIRE( stringOutput.find("api") != std::string::npos );
   REQUIRE( stringOutput.find("worker") != std::string::npos );
   REQUIRE( stringOutput.find("job failed") != std::string::npos );
}

TEST_CASE("[log] terminal dump prints aligned formatted records", "[log]")
{
   using gd::log::severity;
   std::ostringstream ostreamOutput;
   gd::log::terminal_options optionsTerminal;
   optionsTerminal.set_severity_column(2);
   optionsTerminal.set_severity_width(11);
   optionsTerminal.set_message_gap(2);
   optionsTerminal.set_argument_separator(" | ");
   optionsTerminal.set_color_enabled(true);

   gd::log::basic_logger<> loggerBasic;
   loggerBasic.set_callback(gd::log::terminal_callback_g(ostreamOutput, optionsTerminal));
   loggerBasic.warning().field("component", "cache") << "cache miss", 5;
   loggerBasic.error().field("component", "worker") << "retry exhausted", 3;
   loggerBasic.information().field("component", "api") << "request complete", 200;

   REQUIRE( loggerBasic.size() == 3 );
   REQUIRE( loggerBasic.dump() == 3 );
   REQUIRE( loggerBasic.empty() );

   const auto stringOutput = ostreamOutput.str();
   std::cout << "\nFormatted terminal log dump:\n" << stringOutput << std::flush;
   REQUIRE( stringOutput.find("\x1b[33mwarning\x1b[0m") != std::string::npos );
   REQUIRE( stringOutput.find("\x1b[31merror\x1b[0m") != std::string::npos );
   REQUIRE( stringOutput.find("\x1b[32minformation\x1b[0m") != std::string::npos );
   REQUIRE( stringOutput.find("cache miss | 5") != std::string::npos );
   REQUIRE( stringOutput.find("retry exhausted | 3") != std::string::npos );
   REQUIRE( stringOutput.find("request complete | 200") != std::string::npos );
}
