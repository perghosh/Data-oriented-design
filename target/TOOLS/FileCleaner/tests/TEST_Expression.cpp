#include <array>
#include <chrono>
#include <fstream>


#include "gd/gd_utf8.h"
#include "gd/gd_arguments.h"
#include "gd/gd_cli_options.h"
#include "gd/gd_file.h"
#include "gd/gd_variant.h"
#include "gd/gd_table_column-buffer.h"
#include "gd/io/gd_io_archive_stream.h"
#include "gd/io/gd_io_repository_stream.h"
#include "gd/expression/gd_expression_token.h"
#include "gd/expression/gd_expression_code.h"
#include "gd/expression/gd_expression_method_01.h"
#include "gd/expression/gd_expression_method_02.h"

#include "main.h"

#include "../Document.h"
#include "../Application.h"

#include "catch2/catch_amalgamated.hpp"

/// Generate path to data folder where files are located for tests
std::string GetDataFolder()
{
   return FOLDER_GetRoot_g("target/TOOLS/FileCleaner/tests/data");
}

/*
auto valueResult = gd::expression::token::calculate_s("length( text )", { {"text", "0123456789012345"} });
auto valueResult = gd::expression::token::calculate_s( "10 - -10" );
auto valueResult = gd::expression::token::calculate_s("min( 100, 200 ) + 999 + max( 10, 30 )");
auto valueResult = gd::expression::token::calculate_s( "10 >= x", {{"x", 10}} );
*/

TEST_CASE("[expression] code", "[expression]") {
/*
std::string stringCode = R"(
x = 1
if x > 0
begin
    y = x * 2
end
else << NOT WORKING
begin
    y = 0
end

while x < 10
begin
    x = x + 1
end

for i = 1, 10, 1 << NOT WORKING
begin
    x = x + i
end
)";
*/

std::string stringCode = R"(
x = 1

if x < 2
begin
    x += 1;
   console::println( "first: x = " + x );
end
else
begin
    x += 2;
   console::println( "first: x = " + x );
end

function add_to_x( delta )
begin
   x = x + delta;
   console::println( "func: x = " + x );
end

add_to_x( 3 )

for i = 1, i < 10, i = i + 1
begin
   x = x + i;
   console::println( "x = " + x );
end
)";

   gd::expression::runtime runtime_;
   runtime_.add({ (unsigned)gd::expression::uMethodDefaultSize_g, gd::expression::pmethodDefault_g, "" });
   runtime_.add({ (unsigned)gd::expression::uMethodStringSize_g, gd::expression::pmethodString_g, "str" });
   runtime_.add({ (unsigned)gd::expression::uMethodConsoleSize_g, gd::expression::pmethodConsole_g, "console" });
   runtime_.add("x", int64_t(0));
   gd::expression::code code_;
   auto [bOk, stringError] = code_.compile(stringCode, runtime_);

   if( bOk )
   {
      gd::expression::value result_;
      auto error_ = code_.execute(runtime_, &result_);
      if(error_.first == false)
      {
         std::cout << "Error: " << error_.second << std::endl;
      }

      gd::expression::value y_( runtime_.get_variable( "y" ) );
      std::cout << "y = " << y_.as_string() << std::endl;
      gd::expression::value x_( runtime_.get_variable( "x" ) );
      std::cout << "x = " << x_.as_string() << std::endl;
   }

   std::string stringCodeDump = code_.dump();
   std::cout << "Code dump:\n" << stringCodeDump << std::endl;

}

TEST_CASE("[expression] code lua", "[expression]") {
std::string stringCode = R"(
x = 1
if x > 2 then
  y = x * 2;
  y = y * x * 2;
else 
  y = 111; y = 1000;
end

counter = 0
while counter < 10 do
  counter = counter + 1;
end

counter = 0
while counter < 10 do
  counter = counter + 1;
end

while counter < 20 do
  counter = counter + 1;
end

)";


   gd::expression::runtime runtime_;
   runtime_.add("x", int64_t(0));
   gd::expression::code code_;
   auto [bOk, stringError] = code_.compile_lua(stringCode, runtime_);

   if( bOk )
   {
      gd::expression::value result_;
      code_.execute(runtime_, &result_);
      gd::expression::value y_( runtime_.get_variable( "y" ) );
      std::cout << "y = " << y_.as_string() << std::endl;
      gd::expression::value x_( runtime_.get_variable( "x" ) );
      std::cout << "x = " << x_.as_string() << std::endl;
      gd::expression::value counter_( runtime_.get_variable( "counter" ) );
      std::cout << "counter = " << counter_.as_string() << std::endl;
   }
}

/*
  c += 'g'

*/

TEST_CASE("[expression] code lua 2", "[expression]") {
std::string stringCode = R"(

x = 3; z = 5

c = 'h'

g = "b"

g = g + c

if x > 2 then
  y = x * 2;
  y = y * x * 2;
  
  c += 'g'
else 
  y = 111; y = 1000;
end

counter = 0
while counter < 10 do
  counter = counter + 1;
  z += counter
end

counter = 0
while counter < 10 do
  counter = counter + 1;
end

while counter < 20 do
  counter = counter + 1;
end

z = x * y

)";
   std::cout << std::endl;

   gd::expression::runtime runtime_;
   runtime_.add("x", int64_t(0));
   gd::expression::code code_;
   auto [bOk, stringError] = code_.compile_lua(stringCode, runtime_);

   if( bOk )
   {
      gd::expression::value result_;
      code_.execute(runtime_, &result_);
      gd::expression::value y_( runtime_.get_variable( "y" ) );
      std::cout << "y = " << y_.as_string() << std::endl;
      gd::expression::value x_( runtime_.get_variable( "x" ) );
      std::cout << "x = " << x_.as_string() << std::endl;
      gd::expression::value z_( runtime_.get_variable( "z" ) );
      std::cout << "z = " << z_.as_string() << std::endl;
      gd::expression::value c_( runtime_.get_variable( "c" ) );
      std::cout << "c = " << c_.as_string() << std::endl;
      gd::expression::value g_(runtime_.get_variable("g"));
      std::cout << "g = " << g_.as_string() << std::endl;
      gd::expression::value counter_( runtime_.get_variable( "counter" ) );
      std::cout << "counter = " << counter_.as_string() << std::endl;
   }

   std::cout << std::endl;
}

TEST_CASE("[expression] compound assignments", "[expression]") {
   gd::expression::runtime runtime_( { { "value", int64_t{ 12 } } } );

   gd::expression::token::calculate_s("value *= 3", runtime_);
   CHECK(std::get<int64_t>(runtime_.get_variable("value")) == 36);

   gd::expression::token::calculate_s("value /= 4", runtime_);
   CHECK(std::get<int64_t>(runtime_.get_variable("value")) == 9);

   gd::expression::token::calculate_s("value %= 4", runtime_);
   CHECK(std::get<int64_t>(runtime_.get_variable("value")) == 1);

   gd::expression::token::calculate_s("value |= 6", runtime_);
   CHECK(std::get<int64_t>(runtime_.get_variable("value")) == 7);

   gd::expression::token::calculate_s("value &= 3", runtime_);
   CHECK(std::get<int64_t>(runtime_.get_variable("value")) == 3);

   gd::expression::token::calculate_s("value ^= 2", runtime_);
   CHECK(std::get<int64_t>(runtime_.get_variable("value")) == 1);

   gd::expression::token::calculate_s("value <<= 4", runtime_);
   CHECK(std::get<int64_t>(runtime_.get_variable("value")) == 16);

   gd::expression::token::calculate_s("value >>= 2", runtime_);
   CHECK(std::get<int64_t>(runtime_.get_variable("value")) == 4);

   CHECK_THROWS_AS(gd::expression::token::calculate_s("value /= 0", runtime_), std::invalid_argument);
   CHECK(std::get<int64_t>(runtime_.get_variable("value")) == 4);

   CHECK_THROWS_AS(gd::expression::token::calculate_s("value %= 0", runtime_), std::invalid_argument);
   CHECK(std::get<int64_t>(runtime_.get_variable("value")) == 4);
}


TEST_CASE("[expression] vararg", ".[expression]") {
   {
      {
         auto valueResult = gd::expression::token::calculate_s( "any_true( str::has( 'path', 'exe' ) , 1,2,3,4)" );
         std::cout << "Result: " << valueResult.as_string() << std::endl;
      }

      {
         auto valueResult = gd::expression::token::calculate_s( "MAXIMUM = 100; MAXIMUM" );
         std::cout << "Result: " << valueResult.as_string() << std::endl;
      }
      
      {
         auto valueResult = gd::expression::token::calculate_s( "MAXIMUM = 100; MAXIMUM = 111; MAXIMUM" );
         std::cout << "Result: " << valueResult.as_string() << std::endl;
      }

      {
         auto valueResult = gd::expression::token::calculate_s( "MAXIMUM = max(20, 40); MAXIMUM" );
         std::cout << "Result: " << valueResult.as_string() << std::endl;
      }

      auto valueResult = gd::expression::token::calculate_s( "x = 10; x" );
      std::cout << "Result: " << valueResult.as_string() << std::endl;

      valueResult = gd::expression::token::calculate_s("sum( 1,1,1 )");
      std::cout << "Result: " << valueResult.as_string() << std::endl;

      valueResult = gd::expression::token::calculate_s( "sum( '1','2','3' )" );
      std::cout << "Result: " << valueResult.as_string() << std::endl;
   }
}

TEST_CASE("[expression] test expression", "[expression]") {
   {
      auto valueResult = gd::expression::token::calculate_s("str::tolower( text )", { {"text", "ABCDEFGHI"} });
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      valueResult = gd::expression::token::calculate_s("min( 100, 200 ) + 999 + max( 10, 30 )", { {"text", "0123456789012345"} });
      std::cout << "Result: " << valueResult.as_string() << std::endl;
   }
}


TEST_CASE( "[expression] create and read", ".[expression]" ) {
   CApplication application;
   application.Initialize();

   {
      auto valueResult = gd::expression::token::calculate_s("str::tolower( text )", { {"text", "ABCDEFGHI"} });
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      valueResult = gd::expression::token::calculate_s("min( 100, 200 ) + 999 + max( 10, 30 )", { {"text", "0123456789012345"} });
      std::cout << "Result: " << valueResult.as_string() << std::endl;
   }



   {
      auto valueResult = gd::expression::token::calculate_s( "x = 10; x" );
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      std::unique_ptr<gd::expression::runtime> pruntime;
      valueResult = gd::expression::token::calculate_s( "x = 10; y = 11; z = 12;", pruntime );
      auto variables_ = pruntime->get_all_variables();
      for( auto& it : variables_ ) {
         std::cout << "Variable: " << it.first << " = " << gd::expression::value( it.second ).as_string() << std::endl;
      }

      valueResult = gd::expression::token::calculate_s( "max(20, 40)" );
      std::cout << "Result: " << valueResult.as_string() << std::endl;

      valueResult = gd::expression::token::calculate_s( "max = max(20, 40); max" );
      std::cout << "Result: " << valueResult.as_string() << std::endl;

      valueResult = gd::expression::token::calculate_s( "max( (20 + 40), (10000 + 10) )" );
      std::cout << "Result: " << valueResult.as_string() << std::endl;

      valueResult = gd::expression::token::calculate_s( "max = max( (20 + 40), (10 + 10) ); min = min( (20 + 40), (10 + 10) ); min" );
      std::cout << "Result: " << valueResult.as_string() << std::endl;


      //std::cout << "Result: " << valueResult.as_string() << std::endl;
   }


   {
      auto valueResult = gd::expression::token::calculate_s("str::length( text )", { {"text", "0123456789012345"} });
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      valueResult = gd::expression::token::calculate_s("min( 100, 200 ) + 999 + max( 10, 30 )", { {"text", "0123456789012345"} });
      std::cout << "Result: " << valueResult.as_string() << std::endl;
   }


   {
      auto valueResult = gd::expression::token::calculate_s( "10 - -10" );
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      valueResult = gd::expression::token::calculate_s( "1 * -1" );
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      valueResult = gd::expression::token::calculate_s( "-1" );
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      std::cout << "\n\n";
   }


   {
      auto valueResult = gd::expression::token::calculate_s( "10 >= x", {{"x", 10}} );
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      valueResult = gd::expression::token::calculate_s( "10 > x", {{"x", 10}} );
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      valueResult = gd::expression::token::calculate_s( "10 < x", {{"x", 10}} );
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      std::cout << "\n\n";
   }

   {
      gd::expression::runtime runtime( []( auto string_, auto* pvalue_ ) -> bool {  
         if( string_ == "x" ) { *pvalue_ = 10; return true; }
         return false;
      });

      auto valueResult = gd::expression::token::calculate_s( "10 >= x", runtime );
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      valueResult = gd::expression::token::calculate_s( "10 * 10 * x", runtime );
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      std::cout << "\n\n";
   }



   {
      std::vector<gd::expression::token> vectorToken;
      std::string stringExpression = "10 + x";
      // tokenize the expression
      auto result_ = gd::expression::token::parse_s(stringExpression.c_str(), stringExpression.c_str() + stringExpression.length(), vectorToken, gd::expression::tag_formula{}); REQUIRE(result_.first == true);
      // prepare the expression
      std::vector<gd::expression::token> vectorCalculate;
      gd::expression::token::compile_s(vectorToken, vectorCalculate, gd::expression::tag_postfix{});

      gd::expression::runtime runtime( {{"x", 10}} );
      gd::expression::value valueResult;
      gd::expression::token::calculate_s(vectorCalculate, &valueResult, runtime);
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      for( const auto& it : vectorCalculate ) { std::cout << "[ \"" << it.get_name() << "\" (" << it.get_type() << ") ] "; }
      std::cout << "\n\n";
   }


   {
      std::vector<gd::expression::token> vectorToken;
      std::string stringExpression = "(10 + 20) * (2 - 1)";
      // tokenize the expression
      auto result_ = gd::expression::token::parse_s(stringExpression.c_str(), stringExpression.c_str() + stringExpression.length(), vectorToken, gd::expression::tag_formula{}); REQUIRE(result_.first == true);
      // prepare the expression
      std::vector<gd::expression::token> vectorCalculate;
      gd::expression::token::compile_s(vectorToken, vectorCalculate, gd::expression::tag_postfix{});

      gd::expression::value valueResult;
      gd::expression::token::calculate_s(vectorCalculate, &valueResult);
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      for( const auto& it : vectorCalculate ) { std::cout << "[ \"" << it.get_name() << "\" (" << it.get_type() << ") ] "; }
      std::cout << "\n\n";
   }

   {
      std::vector<gd::expression::token> vectorToken;
      std::string stringExpression = "10 + 5 * 5";
      // tokenize the expression
      auto result_ = gd::expression::token::parse_s(stringExpression.c_str(), stringExpression.c_str() + stringExpression.length(), vectorToken, gd::expression::tag_formula{}); REQUIRE(result_.first == true);
      // prepare the expression
      std::vector<gd::expression::token> vectorCalculate;
      gd::expression::token::compile_s(vectorToken, vectorCalculate, gd::expression::tag_postfix{});

      gd::expression::value valueResult;
      gd::expression::token::calculate_s(vectorCalculate, &valueResult);
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      for( const auto& it : vectorCalculate ) { std::cout << "[ \"" << it.get_name() << "\" (" << it.get_type() << ") ] "; }
      std::cout << "\n\n";
   }

   {
      std::vector<gd::expression::token> vectorToken;
      std::string stringExpression = "5.0 / 3.0 + 7";
      // tokenize the expression
      auto result_ = gd::expression::token::parse_s(stringExpression.c_str(), stringExpression.c_str() + stringExpression.length(), vectorToken, gd::expression::tag_formula{}); REQUIRE(result_.first == true);
      // prepare the expression
      std::vector<gd::expression::token> vectorCalculate;
      gd::expression::token::compile_s(vectorToken, vectorCalculate, gd::expression::tag_postfix{});

      gd::expression::value valueResult;
      gd::expression::token::calculate_s(vectorCalculate, &valueResult);
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      for( const auto& it : vectorCalculate ) { std::cout << "[ \"" << it.get_name() << "\" (" << it.get_type() << ") ] "; }
      std::cout << "\n\n";
   }

   {
      std::vector<gd::expression::token> vectorToken;
      std::string stringExpression = "5.0 / 3.0 + 7.0 * 5 / 2";
      // tokenize the expression
      auto result_ = gd::expression::token::parse_s(stringExpression.c_str(), stringExpression.c_str() + stringExpression.length(), vectorToken, gd::expression::tag_formula{}); REQUIRE(result_.first == true);
      // prepare the expression
      std::vector<gd::expression::token> vectorCalculate;
      gd::expression::token::compile_s(vectorToken, vectorCalculate, gd::expression::tag_postfix{});

      gd::expression::value valueResult;
      gd::expression::token::calculate_s(vectorCalculate, &valueResult);
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      for( const auto& it : vectorCalculate ) { std::cout << "[ \"" << it.get_name() << "\" (" << it.get_type() << ") ] "; }
      std::cout << "\n\n";
   }

   {
      std::vector<gd::expression::token> vectorToken;
      std::string stringExpression = "5 == 5";
      // tokenize the expression
      auto result_ = gd::expression::token::parse_s(stringExpression.c_str(), stringExpression.c_str() + stringExpression.length(), vectorToken, gd::expression::tag_formula{}); REQUIRE(result_.first == true);
      // prepare the expression
      std::vector<gd::expression::token> vectorCalculate;
      gd::expression::token::compile_s(vectorToken, vectorCalculate, gd::expression::tag_postfix{});

      gd::expression::value valueResult;
      gd::expression::token::calculate_s(vectorCalculate, &valueResult);
      std::cout << "Result: " << valueResult.as_string() << std::endl;
      for( const auto& it : vectorCalculate ) { std::cout << "[ \"" << it.get_name() << "\" (" << it.get_type() << ") ] "; }
      std::cout << "\n\n";
   }
}

TEST_CASE("[expression] compound assignment", "[expression]")
{
   for(bool bOptimize : { false, true })
   {
      gd::expression::runtime runtime_;
      runtime_.set_optimize(bOptimize);

      auto calculate_ = [&](const std::string_view stringExpression, gd::expression::value* pvalueResult)
      {
         std::vector<gd::expression::token> vectorToken;
         auto result_ = gd::expression::token::parse_s(
            stringExpression, vectorToken, gd::expression::tag_formula{}
         );
         if(result_.first == false) { return result_; }

         std::vector<gd::expression::token> vectorCalculate;
         result_ = gd::expression::token::compile_s(vectorToken, vectorCalculate, gd::expression::tag_postfix{});
         if(result_.first == false) { return result_; }

         return gd::expression::token::calculate_s(vectorCalculate, pvalueResult, runtime_);
      };

      gd::expression::value valueResult;
      auto result_ = calculate_("x = 10; x += 5; x", &valueResult);
      INFO(result_.second);
      REQUIRE(result_.first);
      CHECK(valueResult.get_integer() == 15);

      result_ = calculate_("x = 1; x += 2 * 3; x", &valueResult);
      INFO(result_.second);
      REQUIRE(result_.first);
      CHECK(valueResult.get_integer() == 7);

      result_ = calculate_("x = 10; x -= 3; x", &valueResult);
      INFO(result_.second);
      REQUIRE(result_.first);
      CHECK(valueResult.get_integer() == 7);

      result_ = calculate_("s = 'a'; s += 'b'; s", &valueResult);
      INFO(result_.second);
      REQUIRE(result_.first);
      CHECK(valueResult.get_string() == "ab");

      result_ = calculate_("y += 1", &valueResult);
      CHECK_FALSE(result_.first);
      CHECK(result_.second.find("Compound assignment failed for variable: y") != std::string::npos);

      runtime_.set_variable("b", true);
      result_ = calculate_("b += 1", &valueResult);
      CHECK_FALSE(result_.first);
      gd::expression::value valueBoolean(runtime_.get_variable("b"));
      CHECK(valueBoolean.is_bool());
      CHECK(valueBoolean.get_bool());
   }
}

TEST_CASE("[expression] operator lookup", "[expression]")
{
   using enumOperator = gd::expression::token::enumOperator;
   constexpr std::array<std::pair<std::string_view, uint32_t>, 34> arrayOperator = {{
      {"+", enumOperator::eOperatorAdd}, {"-", enumOperator::eOperatorSubtract},
      {"+=", enumOperator::eOperatorAddAssign}, {"=", enumOperator::eOperatorAssign},
      {"&", enumOperator::eOperatorBitwiseAnd}, {"&=", enumOperator::eOperatorBitwiseAndAssign},
      {"~", enumOperator::eOperatorBitwiseNot}, {"|", enumOperator::eOperatorBitwiseOr},
      {"|=", enumOperator::eOperatorBitwiseOrAssign}, {"^", enumOperator::eOperatorBitwiseXor},
      {"^=", enumOperator::eOperatorBitwiseXorAssign}, {",", enumOperator::eOperatorComma},
      {"--", enumOperator::eOperatorDecrement}, {"/", enumOperator::eOperatorDivide},
      {"/=", enumOperator::eOperatorDivideAssign}, {"==", enumOperator::eOperatorEqual},
      {">", enumOperator::eOperatorGreaterThan}, {">=", enumOperator::eOperatorGreaterThanEqual},
      {"++", enumOperator::eOperatorIncrement}, {"<<", enumOperator::eOperatorLeftShift},
      {"<<=", enumOperator::eOperatorLeftShiftAssign}, {"<", enumOperator::eOperatorLessThan},
      {"<=", enumOperator::eOperatorLessThanEqual}, {"&&", enumOperator::eOperatorLogicalAnd},
      {"!", enumOperator::eOperatorLogicalNot}, {"||", enumOperator::eOperatorLogicalOr},
      {"%", enumOperator::eOperatorModulus}, {"%=", enumOperator::eOperatorModulusAssign},
      {"*", enumOperator::eOperatorMultiply}, {"*=", enumOperator::eOperatorMultiplyAssign},
      {"!=", enumOperator::eOperatorNotEqual}, {">>", enumOperator::eOperatorRightShift},
      {">>=", enumOperator::eOperatorRightShiftAssign}, {"-=", enumOperator::eOperatorSubtractAssign}
   }};

   for(const auto& pairOperator : arrayOperator)
   {
      CHECK(gd::expression::token::operator_s(pairOperator.first) == pairOperator.second);
      CHECK(gd::expression::token::operator_s(pairOperator.second) == pairOperator.first);
   }

   CHECK(gd::expression::token::operator_s("") == enumOperator::eOperatorNone);
   CHECK(gd::expression::token::operator_s("unknown") == enumOperator::eOperatorNone);
   CHECK(gd::expression::token::operator_s("??") == enumOperator::eOperatorNone);
}
