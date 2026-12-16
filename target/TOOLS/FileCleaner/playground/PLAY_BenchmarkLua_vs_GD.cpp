// PLAY_BenchmarkLua_vs_GD.cpp : benchmark Lua (sol2) against the GD expression engine
//
// Compares matched workloads between the two scripting approaches:
//   1. setup        - Lua: create state + open base library + short script
//                     GD:  create runtime + register method registries + add variables
//   2. short script - Lua: create state + compile + execute "value = 1 + 2 * 3"
//                     GD:  create code + compile + execute "x = 1 + 2 * 3"
//   3. expression   - Lua: pre-compiled function returning 1 + 2 * 3
//                     GD:  token::calculate_s("1 + 2 * 3") - parse + evaluate per call
//   4. pure loop    - Lua: for loop, 1000 iterations, integer arithmetic only
//                     GD:  compiled for-loop, "total = total + i"
//   5. C++ call     - Lua: for loop calling benchmark_add bound via sol::set_function
//                     GD:  compiled for-loop calling benchmark_add bound via method registry
//
// Note: the GD "total" variable accumulates across iterations and runs because it
// lives in the runtime; the work per iteration is identical to the Lua loop with
// its fresh local. Values stay far below int64 overflow for these run counts.

#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "gd/gd_benchmark.h"

#include "gd/expression/gd_expression_code.h"
#include "gd/expression/gd_expression_method_01.h"
#include "gd/expression/gd_expression_runtime.h"
#include "gd/expression/gd_expression_token.h"
#include "gd/expression/gd_expression_value.h"

#include "lua/sol.hpp"

#include "catch2/catch_amalgamated.hpp"

namespace {

   /// <summary>Plain C++ function exposed to Lua for call-through benchmarking.</summary>
   int32_t benchmark_add_s(int32_t iLeft, int32_t iRight)
   {
      return iLeft + iRight;
   }

   /// <summary>C++ function exposed to the GD expression engine as method "benchmark_add".</summary>
   std::pair<bool, std::string> benchmark_add_g(const std::vector<gd::expression::value>& vectorArgument, gd::expression::value* pvalueResult)
   {
      assert(vectorArgument.size() > 1);
      const int64_t iLeft = vectorArgument[0].as_integer();
      const int64_t iRight = vectorArgument[1].as_integer();
      *pvalueResult = iLeft + iRight;
      return { true, {} };
   }

   /// <summary>Single-entry method registry bound into the benchmark runtime.</summary>
   const gd::expression::method pmethodBenchmark_g[] =
   {
      { (void*)&benchmark_add_g, "benchmark_add", 2, 1 },   // benchmark_add(a, b) - a + b
   };

   constexpr unsigned uMethodBenchmarkCount_g = sizeof(pmethodBenchmark_g) / sizeof(gd::expression::method);

} // namespace

TEST_CASE("[benchmark] Lua sol2 vs GD expression", "[benchmark]")
{
   using namespace gd::expression;

   constexpr unsigned uRunIterations = 100;
   constexpr unsigned uWarmupCount = 5;
   constexpr int32_t iLoopCount = 1000;

   // ---------------------------------------------------------------- Lua setup
   sol::state luaState;
   luaState.open_libraries(sol::lib::base, sol::lib::math);
   luaState.set_function("benchmark_add", &benchmark_add_s);
   luaState.script("function benchmark_loop(iCount)\n"
                   "  local iTotal = 0\n"
                   "  for iIndex = 1, iCount do\n"
                   "    iTotal = iTotal + benchmark_add(iIndex, 1)\n"
                   "  end\n"
                   "  return iTotal\n"
                   "end");
   luaState.script("function benchmark_loop_pure(iCount)\n"
                   "  local iTotal = 0\n"
                   "  for iIndex = 1, iCount do\n"
                   "    iTotal = iTotal + iIndex\n"
                   "  end\n"
                   "  return iTotal\n"
                   "end");
   luaState.script("function eval_simple()\n"
                   "  return 1 + 2 * 3\n"
                   "end");
   sol::function luaBenchmarkLoop = luaState["benchmark_loop"];
   sol::function luaBenchmarkLoopPure = luaState["benchmark_loop_pure"];
   sol::function luaEvalSimple = luaState["eval_simple"];
   REQUIRE(luaBenchmarkLoop.valid());
   REQUIRE(luaBenchmarkLoopPure.valid());
   REQUIRE(luaEvalSimple.valid());

   // ----------------------------------------------------------------- GD setup
   gd::expression::runtime runtime_;
   runtime_.add({ (unsigned)uMethodBenchmarkCount_g, pmethodBenchmark_g, "" });
   runtime_.add({ (unsigned)uMethodDefaultSize_g, pmethodDefault_g, "" });
   runtime_.add("x", int64_t(0));
   runtime_.add("i", int64_t(0));
   runtime_.add("total", int64_t(0));

   const int iTotalIndex = runtime_.find_variable("total");
   const int iXIndex = runtime_.find_variable("x");
   REQUIRE(iTotalIndex >= 0);
   REQUIRE(iXIndex >= 0);

   // Compiled loop programs; compile cost is measured separately in benchmark 2.
   gd::expression::code codeLoopPure_;
   auto [bCompilePureOk, stringCompilePureError] = codeLoopPure_.compile(
      "for i = 1, i <= 1000, i = i + 1\nbegin\n   total = total + i\nend\n", runtime_);
   INFO(stringCompilePureError);
   REQUIRE(bCompilePureOk);

   gd::expression::code codeLoopCall_;
   auto [bCompileCallOk, stringCompileCallError] = codeLoopCall_.compile(
      "for i = 1, i <= 1000, i = i + 1\nbegin\n   total = total + benchmark_add(i, 1)\nend\n", runtime_);
   INFO(stringCompileCallError);
   REQUIRE(bCompileCallOk);

   auto print_result = [](const char* pbszName, const auto& result)
   {
      std::cout << "\nLua/GD benchmark: " << pbszName << "\n";
      std::cout << "Mean: " << (result.mean() / 1'000.0) << " us\n";
      std::cout << "Minimum: " << (result.min_time() / 1'000.0) << " us\n";
      std::cout << "Maximum: " << (result.max_time() / 1'000.0) << " us\n";
      std::cout << "Total: " << (result.total_duration() / 1'000'000.0) << " ms\n";
   };

   volatile int32_t iSinkLua = 0;
   volatile int64_t iSinkGd = 0;

   // ------------------------------------------------ 1. engine setup / start-up
   const auto resultLuaSetup = gd::benchmark::run_s(
      [&]()
      {
         sol::state luaNewState;
         luaNewState.open_libraries(sol::lib::base);
         luaNewState.script("result = 42");
         return luaNewState["result"].get<int32_t>();
      }, uRunIterations, uWarmupCount);

   const auto resultGdSetup = gd::benchmark::run_s(
      [&]()
      {
         gd::expression::runtime runtimeNew_;
         runtimeNew_.add({ (unsigned)uMethodBenchmarkCount_g, pmethodBenchmark_g, "" });
         runtimeNew_.add({ (unsigned)uMethodDefaultSize_g, pmethodDefault_g, "" });
         runtimeNew_.add("x", int64_t(0));
         return runtimeNew_.find_variable("x");
      }, uRunIterations, uWarmupCount);

   // ------------------------------------- 2. short script, create + compile + run
   const auto resultLuaScript = gd::benchmark::run_s(
      [&]()
      {
         sol::state luaScriptState;
         luaScriptState.open_libraries(sol::lib::base);
         luaScriptState.script("value = 1 + 2 * 3");
         return luaScriptState["value"].get<int32_t>();
      }, uRunIterations, uWarmupCount);

   const auto resultGdScript = gd::benchmark::run_s(
      [&]()
      {
         gd::expression::code codeNew_;
         auto [bCompiled, stringCompileError] = codeNew_.compile("x = 1 + 2 * 3", runtime_);
         if( bCompiled == false ) { FAIL("GD script compile: " << stringCompileError); }
         gd::expression::value valueResultNew_;
         auto [bExecuted, stringExecuteError] = codeNew_.execute(runtime_, &valueResultNew_);
         if( bExecuted == false ) { FAIL("GD script execute: " << stringExecuteError); }
         const gd::expression::value valueX_( runtime_.get_variable( static_cast<size_t>(iXIndex) ) );
         iSinkGd = valueX_.as_integer();
         return valueX_.as_integer();
      }, uRunIterations, uWarmupCount);
   REQUIRE(iSinkGd == 7);

   // ------------------------- 3. steady-state simple expression (Lua pre-compiled call vs GD parse+eval)
   const auto resultLuaExpr = gd::benchmark::run_s(
      [&]()
      {
         const int32_t iResult = luaEvalSimple();
         iSinkLua = iResult;
         return iResult;
      }, uRunIterations, uWarmupCount);

   const auto resultGdExpr = gd::benchmark::run_s(
      [&]()
      {
         const gd::expression::value valueResult_ = gd::expression::token::calculate_s("1 + 2 * 3", runtime_);
         iSinkGd = valueResult_.as_integer();
         return valueResult_.as_integer();
      }, uRunIterations, uWarmupCount);

   // ------------------------------------------- 4. loop, 1000 iterations, pure arithmetic
   const auto resultLuaLoopPure = gd::benchmark::run_s(
      [&]()
      {
         const int32_t iResult = luaBenchmarkLoopPure(iLoopCount);
         iSinkLua = iResult;
         return iResult;
      }, uRunIterations, uWarmupCount);

   const auto resultGdLoopPure = gd::benchmark::run_s(
      [&]()
      {
         gd::expression::value valueLast_;
         auto [bExecuted, stringExecuteError] = codeLoopPure_.execute(runtime_, &valueLast_);
         if( bExecuted == false ) { FAIL("GD pure loop execute: " << stringExecuteError); }
         const gd::expression::value valueTotal_( runtime_.get_variable( static_cast<size_t>(iTotalIndex) ) );
         iSinkGd = valueTotal_.as_integer();
         return valueTotal_.as_integer();
      }, uRunIterations, uWarmupCount);

   // -------------------------------------- 5. loop, 1000 iterations, with C++ call per iteration
   const auto resultLuaLoopCall = gd::benchmark::run_s(
      [&]()
      {
         const int32_t iResult = luaBenchmarkLoop(iLoopCount);
         iSinkLua = iResult;
         return iResult;
      }, uRunIterations, uWarmupCount);

   const auto resultGdLoopCall = gd::benchmark::run_s(
      [&]()
      {
         gd::expression::value valueLast_;
         auto [bExecuted, stringExecuteError] = codeLoopCall_.execute(runtime_, &valueLast_);
         if( bExecuted == false ) { FAIL("GD method loop execute: " << stringExecuteError); }
         const gd::expression::value valueTotal_( runtime_.get_variable( static_cast<size_t>(iTotalIndex) ) );
         iSinkGd = valueTotal_.as_integer();
         return valueTotal_.as_integer();
      }, uRunIterations, uWarmupCount);

   // ------------------------------------------------------------------- results
   print_result("Lua: create state + open base + script", resultLuaSetup);
   print_result("GD:  create runtime + register methods", resultGdSetup);
   print_result("Lua: create state + compile + exec script", resultLuaScript);
   print_result("GD:  create code + compile + exec script", resultGdScript);
   print_result("Lua: precompiled simple expression call", resultLuaExpr);
   print_result("GD:  calculate_s simple expression (parse+eval)", resultGdExpr);
   print_result("Lua: pure loop 1000 iterations", resultLuaLoopPure);
   print_result("GD:  compiled for-loop 1000 iterations", resultGdLoopPure);
   print_result("Lua: loop 1000 with sol C++ call", resultLuaLoopCall);
   print_result("GD:  compiled for-loop with method call", resultGdLoopCall);

   CHECK(iSinkLua != 0);
   CHECK(iSinkGd != 0);
}
