#include <cstdint>
#include <iostream>

#include "gd/gd_benchmark.h"

#include "lua/sol.hpp"

#include "catch2/catch_amalgamated.hpp"

namespace {

   /// <summary>Small C++ function exposed to Lua for call-through benchmarking.</summary>
   int32_t benchmark_add_s(int32_t iLeft, int32_t iRight)
   {
      return iLeft + iRight;
   }

} // namespace

TEST_CASE("[benchmark] Lua through sol", "[.benchmark][lua][sol]")
{
   constexpr unsigned uRunIterations = 100;
   constexpr unsigned uWarmupCount = 5;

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

   sol::function luaBenchmarkLoop = luaState["benchmark_loop"];
   REQUIRE(luaBenchmarkLoop.valid());

   auto print_result = [](const char* pbszName, const auto& result)
   {
      std::cout << "\nLua benchmark: " << pbszName << "\n";
      std::cout << "Mean: " << (result.mean() / 1'000.0) << " us\n";
      std::cout << "Minimum: " << (result.min_time() / 1'000.0) << " us\n";
      std::cout << "Maximum: " << (result.max_time() / 1'000.0) << " us\n";
      std::cout << "Total: " << (result.total_duration() / 1'000'000.0) << " ms\n";
   };

   volatile int32_t iSink = 0;

   const auto resultCreateState = gd::benchmark::run_s(
      [&]()
      {
         sol::state luaNewState;
         luaNewState.open_libraries(sol::lib::base);
         luaNewState.script("result = 42");
         return luaNewState["result"].get<int32_t>();
      }, uRunIterations, uWarmupCount);

   const auto resultLuaFunction = gd::benchmark::run_s(
      [&]()
      {
         const int32_t iResult = luaBenchmarkLoop(1'000);
         iSink = iResult;
         return iResult;
      }, uRunIterations, uWarmupCount);

   const auto resultScriptCreate = gd::benchmark::run_s(
      [&]()
      {
         sol::state luaScriptState;
         luaScriptState.open_libraries(sol::lib::base);
         luaScriptState.script("value = 1 + 2 * 3");
         return luaScriptState["value"].get<int32_t>();
      }, uRunIterations, uWarmupCount);

   print_result("create state + open base library", resultCreateState);
   print_result("Lua loop (1000 iterations) with sol C++ call", resultLuaFunction);
   print_result("create state + execute short script", resultScriptCreate);

   CHECK(iSink != 0);
}
