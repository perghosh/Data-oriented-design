#include <array>
#include <cstdint>
#include <cmath>
#include <chrono>
#include <fstream>
#include <memory>
#include <random>

#include "gd/gd_benchmark.h"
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

extern "C"
{
#include "lua/lua.h"
#include "lua/lauxlib.h"
}

#include "main.h"

#include "catch2/catch_amalgamated.hpp"


TEST_CASE("[expression02] extensive expression testing", "[expression02]")
{
   constexpr std::array<std::pair<std::string_view, int64_t>, 12> arrayIntegerExpression = {{
      {"1 + 2 * 3", 7}, {"(1 + 2) * 3", 9}, {"20 - 5 - 3", 12},
      {"20 / 5 / 2", 2}, {"7 % 4", 3}, {"-10 + 3", -7},
      {"10 - -10", 20}, {"1 << 5", 32}, {"32 >> 3", 4},
      {"7 & 3", 3}, {"7 | 8", 15}, {"7 ^ 3", 4}
   }};

   constexpr std::array<std::pair<std::string_view, std::string_view>, 8> arrayStringExpression = {{
      {"'a' + 'b'", "ab"}, {"'hello' == 'hello'", "true"},
      {"'hello' != 'world'", "true"}, {"'left' == 'right'", "false"},
      {"1 == 1", "true"}, {"1 != 2", "true"}, {"2 >= 2", "true"},
      {"2 <= 1", "false"}
   }};

   for(bool bOptimize : { false, true })
   {
      CAPTURE(bOptimize);
      gd::expression::runtime runtime_(
      {
         {"a", int64_t(10)}, {"b", int64_t(4)}, {"name", std::string("DOD")},
         {"enabled", true}, {"disabled", false}, {"ratio", 2.5}
      });
      runtime_.set_optimize(bOptimize);

      for(const auto& pairExpression : arrayIntegerExpression)
      {
         CAPTURE(pairExpression.first);
         gd::expression::value valueInteger = gd::expression::token::calculate_s(pairExpression.first, runtime_);
         CHECK(valueInteger.get_integer() == pairExpression.second);
      }

      gd::expression::value valueResult = gd::expression::token::calculate_s("a + b * 2", runtime_);
      CHECK(valueResult.get_integer() == 18);
      valueResult = gd::expression::token::calculate_s("(a - b) * 3", runtime_);
      CHECK(valueResult.get_integer() == 18);
      valueResult = gd::expression::token::calculate_s("a / b", runtime_);
      CHECK(valueResult.get_integer() == 2);
      valueResult = gd::expression::token::calculate_s("a % b", runtime_);
      CHECK(valueResult.get_integer() == 2);
      valueResult = gd::expression::token::calculate_s("name == 'DOD'", runtime_);
      CHECK(valueResult.get_bool());

      valueResult = gd::expression::token::calculate_s("ratio * 2 + a", runtime_);
      CHECK(std::abs(valueResult.get_double() - 15.0) < 0.000001);

      for(const auto& pairExpression : arrayStringExpression)
      {
         CAPTURE(pairExpression.first);
         valueResult = gd::expression::token::calculate_s(pairExpression.first, runtime_);
         CHECK(valueResult.as_string() == pairExpression.second);
      }

      for(const char* piszExpression : {"missing_value += 1", "missing_value /= 0", "missing_value %= 0"})
      {
         CHECK_THROWS_AS(gd::expression::token::calculate_s(piszExpression, runtime_), std::invalid_argument);
      }

      runtime_.set_variable("a", int64_t(10));
      gd::expression::token::calculate_s("a += 5", runtime_);
      CHECK(gd::expression::value(runtime_.get_variable("a")).get_integer() == 15);
      gd::expression::token::calculate_s("a *= 3", runtime_);
      CHECK(gd::expression::value(runtime_.get_variable("a")).get_integer() == 45);
      gd::expression::token::calculate_s("a -= 5", runtime_);
      CHECK(gd::expression::value(runtime_.get_variable("a")).get_integer() == 40);
   }
}


TEST_CASE("[expression02] extensive code testing", "[expression02]")
{
   for(bool bOptimize : { false, true })
   {
      CAPTURE(bOptimize);
      gd::expression::runtime runtime_;
      runtime_.set_optimize(bOptimize);
      runtime_.add("x", int64_t(1));
      runtime_.add("sum", int64_t(0));
      runtime_.add("counter", int64_t(0));

      const std::string stringCode = R"(
x = 1
if x < 2
begin
   x += 1;
end
else
begin
   x += 10;
end

function add( delta )
begin
   x = x + delta;
end

add( 3 )

for i = 1, i < 10, i = i + 1
begin
   sum = sum + i;
end

while counter < 5
begin
   counter = counter + 1;
   sum = sum + counter;
end
)";

      gd::expression::code code_;
      auto [bOk, stringCompileError] = code_.compile(stringCode, runtime_);
      INFO(stringCompileError);
      REQUIRE(bOk);

      gd::expression::value valueResult;
      auto [bExecuted, stringExecutionError] = code_.execute(runtime_, &valueResult);
      INFO(stringExecutionError);
      REQUIRE(bExecuted);

      CHECK(gd::expression::value(runtime_.get_variable("x")).get_integer() == 5);
      CHECK(gd::expression::value(runtime_.get_variable("sum")).get_integer() == 60);
      CHECK(gd::expression::value(runtime_.get_variable("counter")).get_integer() == 5);

      gd::expression::code codeLua;
      const std::string stringLua = R"(
x = 2
z = 0
if x >= 2 then
   z = z + 10
else
   z = z + 100
end
i = 1
while i < 5 do
   z = z + i
   i = i + 1
end
while x < 6 do
   x = x + 1
   z = z + x
end
)";
      auto [bLuaOk, stringLuaCompileError] = codeLua.compile_lua(stringLua, runtime_);
      INFO(stringLuaCompileError);
      REQUIRE(bLuaOk);

      gd::expression::value valueLua;
      auto [bLuaExecuted, stringLuaExecutionError] = codeLua.execute(runtime_, &valueLua);
      INFO(stringLuaExecutionError);
      REQUIRE(bLuaExecuted);
      CHECK(gd::expression::value(runtime_.get_variable("x")).get_integer() == 6);
      CHECK(gd::expression::value(runtime_.get_variable("z")).get_integer() == 38);
   }
}

TEST_CASE("[expression02] benchmark optimized vs default", "[expression02][benchmark]")
{
   auto print_result_ = [](const char* piszName, const gd::benchmark::result& result_)
   {
      std::cout << "\nBenchmark: " << piszName << "\n"
                << gd::benchmark::to_string_s(result_, "ns")
                << "Median: " << result_.median() << " ns\n"
                << "P95: " << result_.p95() << " ns\n";
   };

   const std::string stringExpression = "(a * 3 + b * 5 - c / 2) * (d + 1)";
   std::vector<gd::expression::token> vectorToken;
   REQUIRE(gd::expression::token::parse_s(stringExpression, vectorToken,
                                            gd::expression::tag_formula{}).first);
   std::vector<gd::expression::token> vectorPostfix;
   REQUIRE(gd::expression::token::compile_s(vectorToken, vectorPostfix,
                                            gd::expression::tag_postfix{}).first);

   double dDefaultExpressionMedian = 0.0;
   double dOptimizedExpressionMedian = 0.0;

   for(bool bOptimize : { false, true })
   {
      gd::expression::runtime runtime_(
      {
         {"a", int64_t(10)}, {"b", int64_t(7)},
         {"c", int64_t(40)}, {"d", int64_t(3)}
      });
      runtime_.set_optimize(bOptimize);

      bool bExpressionOk = true;
      gd::expression::value valueExpression;
      auto execute_expression_ = [&]() -> bool
      {
         auto pairResult = gd::expression::token::calculate_s(vectorPostfix, &valueExpression, runtime_);
         bExpressionOk = bExpressionOk && pairResult.first;
         return pairResult.first;
      };

      const auto resultExpression = gd::benchmark::run_s(execute_expression_, 5000, 100);
      CHECK(bExpressionOk);
      CHECK(valueExpression.get_integer() == 180);

      if(bOptimize)
      {
         dOptimizedExpressionMedian = resultExpression.median();
         print_result_("expression (optimized)", resultExpression);
      }
      else
      {
         dDefaultExpressionMedian = resultExpression.median();
         print_result_("expression (default)", resultExpression);
      }
   }

   std::cout << "Expression median ratio (optimized / default): "
             << dOptimizedExpressionMedian / dDefaultExpressionMedian << "\n";

   const std::string stringCode = R"(
for i = 1, i < 100, i = i + 1
begin
   x = x + i;
   y = y + x;
   z = z + y;
end
)";

   double dDefaultCodeMedian = 0.0;
   double dOptimizedCodeMedian = 0.0;

   for(bool bOptimize : { false, true })
   {
      gd::expression::runtime runtime_;
      runtime_.set_optimize(bOptimize);
      runtime_.add("x", int64_t(0));
      runtime_.add("y", int64_t(0));
      runtime_.add("z", int64_t(0));

      gd::expression::code code_;
      auto [bCompiled, stringCompileError] = code_.compile(stringCode, runtime_);
      INFO(stringCompileError);
      REQUIRE(bCompiled);

      auto setup_ = [&runtime_]()
      {
         runtime_.set_variable("x", int64_t(0));
         runtime_.set_variable("y", int64_t(0));
         runtime_.set_variable("z", int64_t(0));
      };

      bool bExecutionOk = true;
      auto execute_code_ = [&]() -> bool
      {
         gd::expression::value valueResult;
         auto pairResult = code_.execute(runtime_, &valueResult);
         bExecutionOk = bExecutionOk && pairResult.first;
         return pairResult.first;
      };

      const auto resultCode = gd::benchmark::run_prepared_s(setup_, execute_code_, nullptr, 1000, 50);
      CHECK(bExecutionOk);

      if(bOptimize)
      {
         dOptimizedCodeMedian = resultCode.median();
         print_result_("code (optimized)", resultCode);
      }
      else
      {
         dDefaultCodeMedian = resultCode.median();
         print_result_("code (default)", resultCode);
      }
   }

   std::cout << "Code median ratio (optimized / default): "
             << dOptimizedCodeMedian / dDefaultCodeMedian << "\n";
}

TEST_CASE("[expression02] benchmark method formulas", "[expression02][benchmark]")
{
   const std::array<std::string_view, 2> arrayFormula = {{
      "max(sum(a, b, c), average(a, b, c) + product(2, 3)) + str::length(str::toupper(str::trim(text)))",
      "str::ip_format(ip, 'hex', 32)"
   }};

   std::array<std::vector<gd::expression::token>, arrayFormula.size()> arrayPostfix;
   for(size_t u = 0; u < arrayFormula.size(); ++u)
   {
      std::vector<gd::expression::token> vectorToken;
      auto pairParse = gd::expression::token::parse_s(arrayFormula[u], vectorToken,
                                                       gd::expression::tag_formula{});
      INFO(pairParse.second);
      REQUIRE(pairParse.first);
      auto pairCompile = gd::expression::token::compile_s(vectorToken, arrayPostfix[u],
                                                          gd::expression::tag_postfix{});
      INFO(pairCompile.second);
      REQUIRE(pairCompile.first);
   }

   double dDefaultMedian = 0.0;
   double dOptimizedMedian = 0.0;

   for(bool bOptimize : { false, true })
   {
      gd::expression::runtime runtime_(
      {
         {"a", int64_t(10)}, {"b", int64_t(20)}, {"c", int64_t(30)},
         {"text", std::string(" benchmark ")}, {"ip", std::string("192.168.1.1")}
      });
      runtime_.set_optimize(bOptimize);
      runtime_.add({ static_cast<unsigned>(gd::expression::uMethodDefaultSize_g),
                     gd::expression::pmethodDefault_g, "" });
      runtime_.add({ static_cast<unsigned>(gd::expression::uMethodStringSize_g),
                     gd::expression::pmethodString_g, "str" });

      std::array<gd::expression::value, arrayFormula.size()> arrayValue;
      bool bCalculationOk = true;
      auto calculate_formulas_ = [&]() -> bool
      {
         for(size_t u = 0; u < arrayPostfix.size(); ++u)
         {
            auto pairResult = gd::expression::token::calculate_s(arrayPostfix[u], &arrayValue[u], runtime_);
            bCalculationOk = bCalculationOk && pairResult.first;
            if(!pairResult.first) return false;
         }
         return true;
      };

      const auto resultFormula = gd::benchmark::run_s(calculate_formulas_, 5000, 100);
      CHECK(bCalculationOk);
      CHECK(std::abs(arrayValue[0].as_double() - 69.0) < 0.000001);
      CHECK(!arrayValue[1].as_string().empty());

      if(bOptimize) dOptimizedMedian = resultFormula.median();
      else          dDefaultMedian = resultFormula.median();

      std::cout << "\nBenchmark: method formulas ("
                << (bOptimize ? "optimized" : "default") << ")\n"
                << gd::benchmark::to_string_s(resultFormula, "ns")
                << "Median: " << resultFormula.median() << " ns\n"
                << "P95: " << resultFormula.p95() << " ns\n";
   }

   std::cout << "Method formula median ratio (optimized / default): "
             << dOptimizedMedian / dDefaultMedian << "\n";
}
