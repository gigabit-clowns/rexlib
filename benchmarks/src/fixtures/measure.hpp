// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <catch2/benchmark/catch_benchmark.hpp>
#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/exceptions/unsupported_operation_error.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/array_wait.hpp>

#include <string>
#include <utility>

namespace rexlib
{

/**
 * @brief Wait until the result of an operation is computed.
 */
inline void wait_for(const array &result)
{
	wait(result);
}

/**
 * @brief Wait until both results of an operation are computed.
 */
inline void wait_for(const std::pair<array, array> &results)
{
	wait(results.first);
	wait(results.second);
}

/**
 * @brief Benchmark a call, timed until the results it returns are computed.
 *
 * The call runs once before it is timed, which allocates an output it
 * reuses and builds what the device caches. When that run finds that the
 * device cannot run an operation, the benchmark is reported and left out.
 *
 * @tparam Run A callable without arguments that returns an array or a pair
 * of them.
 * @param name The name of the benchmark.
 * @param run The call.
 */
template <typename Run>
void measure(const std::string &name, const Run &run)
{
	try
	{
		wait_for(run());
	}
	catch (const unsupported_operation_error &error)
	{
		WARN( name << " is left out: " << error.what() );
		return;
	}

	BENCHMARK(std::string(name))
	{
		wait_for(run());
	};
}

} // namespace rexlib
