// @FILE [tag: benchmark] [description: Benchmarking functions for GD library] [name: gd_benchmark.h] [type: header]

#pragma once

#include <array>
#include <chrono>
#include <concepts>
#include <vector>
#include <numeric>
#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>      // std::addressof
#include <atomic>      // std::atomic_signal_fence
#if defined(_MSC_VER) && !defined(__clang__)
#  include <intrin.h>
#endif

#include "gd_arguments.h"

/**
 * @file gd_benchmark.h
 *
 * @brief Provides a benchmarking utility for measuring the performance of functions or code blocks.
 * 
 * Sections — double-click a marker, then Ctrl+F3 / F3 to jump. Repeated markers step through multiple locations.
 *
 *   result__                      - The result of a benchmark run, containing statistics about the execution time.
 *   run_s__                       - Runs a performance benchmark on a given function or lambda statically.
 *   s_pSink__                     - Address sink used by do_not_optimize_s on compilers without inline asm.
 *   do_not_optimize_s__           - Prevents the compiler from optimizing away a value.
 *   output__                      - Functions to convert benchmark results into human-readable formats or argument objects.
 */


#ifndef GD_COMPILER_HAS_CPP26_SUPPORT
//#  error "This file is not being compiled in C++26 mode"
#endif

#ifndef _GD_BEGIN
#define _GD_BEGIN namespace gd {
#define _GD_END }
#endif

_GD_BEGIN



/** ---------------------------------------------------------------------------
 * @brief Measures execution time for a function or lambda over repeated calls.
 *
 * run_s() first executes untimed warm-up calls, then measures each requested
 * iteration using std::chrono::steady_clock. It returns timing
 * statistics without retaining the result in a benchmark object.
 *
 * Three entry points share one implementation, measure_s():
 * - run_s(): warm run, no setup and no flush.
 * - run_cold_s(): like run_s(), but a flusher evicts cache before every sample.
 * - run_prepared_s(): a setup callable runs before every sample, with an
 *   optional flusher. Use it when the measured call changes its own input.
 *
 * The callable must accept no arguments. Capture any required inputs in a
 * lambda. Both void-returning and value-returning callables are supported.
 * Returned values are passed to do_not_optimize_s(); they are not included
 * in the benchmark result.
 *
 * @par Iterations and warm-up
 * The default run performs 100 warm-up calls followed by 1000 measured calls.
 * Supply at least one measured iteration; zero iterations does not produce
 * meaningful minimum and maximum values.
 *
 * Warm-up calls invoke the same callable and can change captured state.
 * Exceptions from the callable propagate to the caller.
 *
 * @par Result fields
 * All duration values are expressed in nanoseconds:
 * - m_uIterations: number of measured calls, excluding warm-up calls.
 * - m_dMedian: median measured execution time.
 * - m_dP95: 95th percentile measured execution time, using the nearest-rank method.
 * - m_dMean: average measured execution time.
 * - m_dMinTime: fastest measured iteration.
 * - m_dMaxTime: slowest measured iteration.
 * - m_dStandardDeviation: sample standard deviation; zero for one iteration.
 * - m_dTotalDurationNs: sum of the measured durations. Warm-up, setup and
 *   flush time are not included.
 *
 * Each field has an accessor: iterations(), median(), p95(), mean(), min_time(),
 * max_time(), standard_deviation() and total_duration().
 *
 * @par Reporting
 * The run functions and the conversion functions are static and do not
 * require a benchmark object.
 * A benchmark object optionally stores a name in m_stringName.
 * The name is not automatically attached to results or printed.
 *
 * to_arguments_s() and to_arguments_print_s() are static methods that
 * convert a result into gd::argument::arguments. Both currently produce
 * the same descriptive keys, such as "Iterations" and "Mean (ns)".
 *
 * @par Measurement considerations
 * Use an optimized build and compare runs under similar conditions.
 * Very short operations may be dominated by timer overhead; consider doing
 * several operations inside each measured call.
 *
 * do_not_optimize_s() is a best-effort optimization barrier. Its effectiveness
 * depends on the compiler; the current MSVC implementation does not provide
 * a strong compiler barrier. Inspect optimized code for critical measurements.
 *
 * ----------------------------------------------------------------------------
 * @par Example: measure copying and sorting a small collection
 * @code{.cpp}
 * #include <algorithm>
 * #include <iostream>
 * #include <vector>
 * #include "gd_benchmark.h"
 *
 * const std::vector<int> vectorInput{ 9, 3, 7, 1, 5 };
 *
 * const auto resultSort = gd::benchmark::run_s(
 *    [&vectorInput]()
 *    {
 *       auto vectorSorted = vectorInput;
 *       std::sort(vectorSorted.begin(), vectorSorted.end());
 *       return vectorSorted;
 *    },
 *    1000,   // Measured calls.
 *    100);   // Warm-up calls.
 *
 * // This measures copying, allocation, and sorting together.
 * std::cout << "Mean: " << resultSort.mean() << " ns\n";
 * std::cout << "Minimum: " << resultSort.min_time() << " ns\n";
 * std::cout << "Maximum: " << resultSort.max_time() << " ns\n";
 * @endcode
 *
 * ----------------------------------------------------------------------------
 * @par Example: convert a result into named arguments
 * @code{.cpp}
 * // Uses resultSort from the preceding example.
 * gd::benchmark benchmarkSort("Copy and sort");                        // The object only holds a name.
 * auto argumentsResult = gd::benchmark::to_arguments_s(resultSort);   // Static, no object needed.
 *
 * std::cout << benchmarkSort.m_stringName << ": "
 *           << argumentsResult["Mean (ns)"].as_double() << " ns\n";
 *
 * // Or format the result directly as text, here with nanoseconds as unit.
 * std::cout << gd::benchmark::to_string_s(resultSort, "ns");
 * @endcode
 *
 * ----------------------------------------------------------------------------
 * @par Example: measure a cold run after flushing the cache
 * @code{.cpp}
 * #include <algorithm>
 * #include <iostream>
 * #include <vector>
 * #include "gd_benchmark.h"
 *
 * const std::vector<int> vectorInput( 100'000, 0 );   // Large enough to be evicted from L1/L2.
 *
 * // Flush up to and including L2 before every sample. The flush is not measured.
 * gd::benchmark::flusher flusherCold( gd::benchmark::flush_settings::l2_s() );
 *
 * const auto resultCold = gd::benchmark::run_cold_s(
 *    [&vectorInput]()
 *    {
 *       auto vectorSorted = vectorInput;
 *       std::sort(vectorSorted.begin(), vectorSorted.end());
 *       return vectorSorted;
 *    },
 *    flusherCold,
 *    200,    // Measured calls, each one preceded by a flush.
 *    2);     // Warm-up calls, flushed too. Removes first-call costs such as lazy init.
 *
 * // Cold timings are noisy, compare the mean and maximum rather than the minimum.
 * std::cout << "Mean: " << resultCold.mean() << " ns\n";
 * std::cout << "Maximum: " << resultCold.max_time() << " ns\n";
 * @endcode
 *
 * ----------------------------------------------------------------------------

 * @par Example: flush only the data under test, or part of a cache level
 * @code{.cpp}
 * // Evict just the input buffer with clflush (x86 only). Everything else stays warm.
 * flusherCold.settings() = gd::benchmark::flush_settings::range_s(
 *    vectorInput.data(), vectorInput.size() * sizeof(int) );
 * const auto resultRange = gd::benchmark::run_cold_s( [&vectorInput]() { return vectorInput.size(); }, flusherCold, 200 );
 *
 * // Walk a quarter of L3, and flush the input buffer as well.
 * flusherCold.settings() = gd::benchmark::flush_settings::partial_s( gd::benchmark::enumCacheLevel::l3, 0.25 );
 * flusherCold.settings().m_vectorRange.push_back( { vectorInput.data(), vectorInput.size() * sizeof(int) } );
 * const auto resultPartial = gd::benchmark::run_cold_s( [&vectorInput]() { return vectorInput.size(); }, flusherCold, 200 );
 * @endcode
 *
 * ----------------------------------------------------------------------------
 * @par Example: prepare state before every sample, warm and cold
 * run_prepared_s() calls a setup callable before every sample, warm-up samples
 * included. Use it when the measured call changes its own input. Without setup,
 * sorting would run on already sorted data from the second sample and on.
 *
 * Order for each sample: setup, flush (if a flusher is passed), start timer,
 * call, stop timer. Setup and flush are not measured. Data written by setup
 * is therefore evicted again before the measured call in the cold run.
 * @code{.cpp}
 * #include <algorithm>
 * #include <iostream>
 * #include <random>
 * #include <vector>
 * #include "gd_benchmark.h"
 *
 * constexpr std::size_t uRunIterations = 100;
 * constexpr std::size_t uWarmupCount = 3;
 *
 * // Fixed seed gives the same data every run.
 * std::mt19937_64 generatorRandom( 42 );
 * std::vector<uint64_t> vectorSource( 100'000 );
 * for( auto& uValue : vectorSource ) { uValue = generatorRandom() % 1'000'000; }
 *
 * std::vector<uint64_t> vectorTarget;
 * vectorTarget.reserve( vectorSource.size() );
 *
 * // Restore unsorted data before every sample.
 * auto setup_ = [&vectorSource, &vectorTarget]() { vectorTarget = vectorSource; };
 *
 * // The measured work. Returning a value keeps the sort from being optimized away.
 * auto sort_ = [&vectorTarget]()
 * {
 *    std::sort( vectorTarget.begin(), vectorTarget.end() );
 *    return vectorTarget.size();
 * };
 *
 * gd::benchmark::flusher flusherCold( gd::benchmark::flush_settings::all_s() );
 *
 * // nullptr as flusher gives the warm counterpart.
 * const auto resultWarm = gd::benchmark::run_prepared_s( setup_, sort_, nullptr, uRunIterations, uWarmupCount );
 * const auto resultCold = gd::benchmark::run_prepared_s( setup_, sort_, &flusherCold, uRunIterations, uWarmupCount );
 *
 * // Durations are nanoseconds, divide to print microseconds.
 * auto print_result_ = []( const char* pbszName, const gd::benchmark::result& result_ )
 * {
 *    std::cout << "\n" << pbszName << "\n";
 *    std::cout << "Mean: " << ( result_.mean() / 1'000.0 ) << " us\n";
 *    std::cout << "Minimum: " << ( result_.min_time() / 1'000.0 ) << " us\n";
 *    std::cout << "Maximum: " << ( result_.max_time() / 1'000.0 ) << " us\n";
 *    std::cout << "Total: " << ( result_.total_duration() / 1'000'000.0 ) << " ms\n";
 * };
 *
 * print_result_( "sort (warm)", resultWarm );
 * print_result_( "sort (cold)", resultCold );
 *
 * // The same setup_ works with other measured callables, for example one
 * // sort_ lambda per column when the data under test is a table.
 * @endcode
 *
 * @note The copy in the first example is measured together with the sort, as in the warm sample.
 *       Each sample is a single call, so the same flusher can be reused with different settings.
 *       In the prepared example the copy in setup_ is not measured, only the sort is.
 *       Pin the thread to one core so the flush and the measured call hit the same caches.
 *
 * @CLASS [tag: benchmark, timing, performance] [pattern: utility] [name: benchmark] [summary: measures callable execution time and reports statistics]
 */
class benchmark
{
public:
   /// @API [tag: types] [description: The result of a benchmark run, containing statistics about the execution time.] [jump: result__]
   /// \brief The result of a benchmark run, containing statistics about the execution time.
   struct result {
      std::size_t iterations() const noexcept { return m_uIterations; }
      double median() const noexcept { return m_dMedian; }
      double p95() const noexcept { return m_dP95; }
      double mean() const noexcept { return m_dMean; }
      double min_time() const noexcept { return m_dMinTime; }
      double max_time() const noexcept { return m_dMaxTime; }
      double standard_deviation() const noexcept { return m_dStandardDeviation; }
      double total_duration() const noexcept { return m_dTotalDurationNs; }

      std::size_t m_uIterations{ 0 };     ///< The number of iterations executed in the benchmark run.
      double m_dMedian{ 0.0 };            ///< The median execution time in nanoseconds.
      double m_dP95{ 0.0 };               ///< The 95th percentile execution time in nanoseconds.
      double m_dMean{ 0.0 };              ///< The mean execution time in nanoseconds.
      double m_dMinTime{ 0.0 };           ///< The minimum execution time in nanoseconds.
      double m_dMaxTime{ 0.0 };           ///< The maximum execution time in nanoseconds.
      double m_dStandardDeviation{ 0.0 }; ///< The standard deviation of the execution time in nanoseconds.
      double m_dTotalDurationNs{ 0.0 };   ///< The total duration of the benchmark run in nanoseconds.
   };

public:
   /// Highest cache level that is evicted by the walk. Evicting level N also clears the levels below it.
   enum class enumCacheLevel { none, l1, l2, l3 };

   /// Memory region that is flushed line by line with clflush (x86 only).
   struct flush_range
   {
      const void* m_pBegin = nullptr;
      std::size_t m_uSize = 0;
   };

   /// How the eviction walk touches memory.
   enum class enumFlushMode { read, write };

   struct flush_settings
   {
      enumCacheLevel m_eLevel = enumCacheLevel::none; ///< Evict by walking a buffer sized for all levels up to this one
      enumFlushMode m_eMode = enumFlushMode::read;    ///< read: evicted lines stay clean (typical), write: lines are dirtied and written back
      bool m_bScatter = true;                         ///< Visit lines in scattered order so prefetchers and replacement heuristics can't follow
      double m_dFraction = 1.0;                       ///< 0..1, how much of the capacity to walk (partial flush)
      double m_dOvershoot = 2.0;                      ///< Walk this many times the combined capacity
      std::size_t m_uPasses = 2;                      ///< Passes over the buffer
      std::size_t m_uL1Size = 0;                      ///< 0 = detect
      std::size_t m_uL2Size = 0;                      ///< 0 = detect
      std::size_t m_uL3Size = 0;                      ///< 0 = detect
      std::vector<flush_range> m_vectorRange;         ///< Specific regions to flush line by line

      static flush_settings all_s() { return { .m_eLevel = enumCacheLevel::l3 }; } ///< flush all levels, plus any ranges
      static flush_settings l1_s() { return { .m_eLevel = enumCacheLevel::l1 }; }  ///< Flush L1 only, plus any ranges
      static flush_settings l2_s() { return { .m_eLevel = enumCacheLevel::l2 }; }  ///< Flush L2 only, plus any ranges
      static flush_settings l3_s() { return { .m_eLevel = enumCacheLevel::l3 }; }  ///< Flush L3 only, plus any ranges
      /// @brief Flush a fraction of the specified level, plus any ranges. Fraction is 0..1, 1 = full level.
      static flush_settings partial_s(enumCacheLevel eLevel, double dFraction) { return { .m_eLevel = eLevel, .m_dFraction = dFraction }; }
      /// @brief Flush a specific memory range, plus any other ranges and the specified level.
      static flush_settings range_s(const void* pBegin, std::size_t uSize) { return { .m_vectorRange = { { pBegin, uSize } } }; }
   };

   /** ------------------------------------------------------------------------
    * @brief Attempts to flush CPU cache lines for a specified memory range.
    */
   class flusher
   {
   public:
      flusher() = default;
      explicit flusher(const flush_settings& settingsFlush) : m_settingsFlush(settingsFlush) {}

      flush_settings& settings() { return m_settingsFlush; }
      void flush();                                                     ///< Evict by walk, then flush ranges
      static bool flush_range_s(const void* pBegin, std::size_t uSize); ///< false if this platform can't flush a range
      static std::size_t cache_size_s(int iLevel);                      ///< Detected size in bytes for level 1, 2 or 3
      static std::size_t line_size_s();                                 ///< Detected cache line size, 64 if unknown

   private:
      void walk(std::size_t uBytes);
      std::size_t walk_bytes(int iLevel, double dFraction);

      inline static volatile std::uint64_t s_uSink = 0;                       // keeps the read walk from being optimized away

      flush_settings m_settingsFlush; ///< Settings for the flush operation, including cache level, mode, and ranges to flush.
      std::unique_ptr<std::uint8_t[]> m_pBuffer; ///< Buffer used for cache eviction walk; allocated as needed based on the flush settings.
      std::size_t m_uBufferSize = 0; ///< Size of the allocated buffer for cache eviction walk; updated when the buffer is resized.
      std::size_t m_uLineSize = 0;   ///< Detected cache line size, 64 if unknown
      std::array<std::size_t, 4> m_arrayCacheSize{}; ///< Detected sizes, index 1..3
   };
   // @API [tag: construction]
public:
   benchmark() {}
   benchmark(const std::string& stringName) : m_stringName(stringName) {}
   // copy
   benchmark(const benchmark& o) { common_construct(o); }
   benchmark(benchmark&& o) noexcept { common_construct(std::move(o)); }
   // assign
   benchmark& operator=(const benchmark& o) { common_construct(o); return *this; }
   benchmark& operator=(benchmark&& o) noexcept { common_construct(std::move(o)); return *this; }

   ~benchmark() {}
private:
   // common copy
   void common_construct(const benchmark& o) { 
      m_stringName = o.m_stringName; 
   }
   void common_construct(benchmark&& o) noexcept {
      m_stringName = std::move(o.m_stringName);
   }

   // @API [tag: operator]
public:


// ## methods ------------------------------------------------------------------
public:
// @API [tag: get, set]

// @API [tag: operation]


protected:
// @API [tag: internal]

public:
// @API [tag: debug]

// ## attributes ----------------------------------------------------------------
public:
   std::string m_stringName; ///< The name of the benchmark, used for identification and reporting.

private:
   struct no_setup { void operator()() const noexcept {} };

// @API [tag: free-functions]
public:

   /** ------------------------------------------------------------------------
    * @brief Measures execution time of a callable over warmup and measured iterations, then returns aggregated timing statistics.
    * @tparam SETUP Type of the setup callable invoked before each measurement sample.
    * @tparam FUNCTION Type of the callable whose execution time is measured.
    * @param setup_ Callable executed before each sample to prepare state; its execution time is not measured.
    * @param function_ Callable being benchmarked; if it returns a value, the value is passed to an optimization barrier.
    * @param pflusher_ Optional flusher used before each measured call to flush relevant state (for example caches); may be null.
    * @param uIterations Number of measured samples used to compute min, max, mean, total, and standard deviation.
    * @param uWarmups Number of warmup samples run before measurement to stabilize execution conditions.
    * @return A result object containing iteration count and timing statistics in nanoseconds, including mean, minimum, maximum, total duration, and standard deviation.
    */
   template <typename SETUP, typename FUNCTION>
   static result measure_s(SETUP&& setup_, FUNCTION&& function_, flusher* pflusher_, std::size_t uIterations, std::size_t uWarmups) {
      constexpr bool bIsVoid = requires { { function_() } -> std::same_as<void>; };

      // ## Benchmark execution of the callable, including setup and optional flush, returning the measured duration in nanoseconds.
      auto benchmark_ = [&]() -> double {
         setup_();                                              // not measured
         if( pflusher_ != nullptr) { pflusher_->flush(); }      // not measured
         std::atomic_thread_fence(std::memory_order_seq_cst);

         auto start_ = std::chrono::steady_clock::now();
         if constexpr (bIsVoid) { function_(); }
         else { do_not_optimize_s(function_()); }
         auto end_ = std::chrono::steady_clock::now();
         return std::chrono::duration<double, std::nano>(end_ - start_).count();
      };

      for(std::size_t uI = 0; uI < uWarmups; ++uI) { benchmark_(); }

      double dMinTime = std::numeric_limits<double>::max(); // Initialize min to maximum possible value for comparison
      double dMaxTime = std::numeric_limits<double>::lowest(); // Initialize max to minimum possible value for comparison
      double dMean = 0.0;  // For Welford's online algorithm to compute mean
      double dM2 = 0.0;    // For Welford's online algorithm to compute variance
      double dTotal = 0.0; // Total duration of all measured iterations
      std::vector<double> vectorDurations;
      vectorDurations.reserve(uIterations);

      // ## Measure the callable over the specified number of iterations, updating statistics using Welford's algorithm for numerical stability.
      for(std::size_t u = 1; u <= uIterations; ++u) {
         double dDuration = benchmark_();
         vectorDurations.push_back(dDuration);
         dTotal += dDuration;
         if( dDuration < dMinTime ) dMinTime = dDuration;
         if( dDuration > dMaxTime ) dMaxTime = dDuration;
         double dDelta = dDuration - dMean;
         dMean += dDelta / u;
         dM2 += dDelta * (dDuration - dMean);
      }

      double dVariance = (uIterations > 1) ? (dM2 / (uIterations - 1)) : 0.0;
       double dMedian = 0.0;
       double dP95 = 0.0;
       if( !vectorDurations.empty() )
       {
          std::sort(vectorDurations.begin(), vectorDurations.end());
          const std::size_t uMiddle = vectorDurations.size() / 2;
          dMedian = (vectorDurations.size() % 2 == 0)
             ? vectorDurations[uMiddle - 1] + (vectorDurations[uMiddle] - vectorDurations[uMiddle - 1]) / 2.0
             : vectorDurations[uMiddle];
          const std::size_t uP95Index = static_cast<std::size_t>(std::ceil(vectorDurations.size() * 0.95)) - 1;
          dP95 = vectorDurations[uP95Index];
       }
      return result{ 
         .m_uIterations = uIterations, 
         .m_dMedian = dMedian,
         .m_dP95 = dP95,
         .m_dMean = dMean, 
         .m_dMinTime = dMinTime,
         .m_dMaxTime = dMaxTime, 
         .m_dStandardDeviation = std::sqrt(dVariance), 
         .m_dTotalDurationNs = dTotal 
      };
   }

public:
   /// ------------------------------------------------------------------------
   /// Warm run: no setup, no flush.
   template <typename FUNCTION>
      requires std::invocable<FUNCTION>
   static result run_s(FUNCTION&& function_, std::size_t uIterations = 1000, std::size_t uWarmups = 100) {
      return measure_s(no_setup{}, function_, nullptr, uIterations, uWarmups);
   }

   /// ------------------------------------------------------------------------
   /// Cold run: same as run_s, plus a flush before every sample (not measured).
   template <typename FUNCTION>
      requires std::invocable<FUNCTION>
   static result run_cold_s(FUNCTION&& function_, flusher& flusher_, std::size_t uIterations = 1000, std::size_t uWarmups = 100) {
      return measure_s(no_setup{}, function_, &flusher_, uIterations, uWarmups);
   }

   /// ------------------------------------------------------------------------
   /// Setup before every sample (not measured). pflusher_ == nullptr gives the warm counterpart.
   template <typename SETUP, typename FUNCTION>
      requires std::invocable<SETUP> && std::invocable<FUNCTION>
   static result run_prepared_s(SETUP&& setup_, FUNCTION&& function_, flusher* pflusher_ = nullptr, std::size_t uIterations = 1000, std::size_t uWarmups = 100) {
      return measure_s(setup_, function_, pflusher_, uIterations, uWarmups);
   }

// @API [tag: conversion] [description: Generate output data from a benchmark result] [jump: output__]

   /// Converts a benchmark result into an argument::arguments object for easier access and manipulation of the result data. 
   static gd::argument::arguments to_arguments_s(const result& result_);

   /// Converts a benchmark result into an argument::arguments object with more descriptive keys for easier access and manipulation of the result data.
   static gd::argument::arguments to_arguments_print_s(const result& result_);

   /// Convert to string for printing or logging.
   static std::string to_string_s(const result& result_, std::string_view stringMeassurment );


   // inside the class (or at namespace scope)
   inline static const volatile void* volatile s_pSink = nullptr;

   template <typename TYPE>
   static void do_not_optimize_s(TYPE && value_) {
#if defined(__GNUC__) || defined(__clang__)
      __asm__ volatile("" : : "g"(std::addressof(value_)) : "memory");
#else
      s_pSink = std::addressof(value_);                    // address escapes through a volatile store
      std::atomic_signal_fence(std::memory_order_seq_cst); // compiler-only barrier, no CPU fence
#endif
   }

};

_GD_END
