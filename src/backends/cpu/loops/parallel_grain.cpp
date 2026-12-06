// SPDX-License-Identifier: GPL-3.0-only

#include "parallel_grain.hpp"

#include <backends/cpu/config.hpp>

#include <core/logger.hpp>

#include <algorithm>
#include <cstdlib>

namespace rexlib
{
namespace cpu
{

namespace
{

const char *const grain_size_environment_variable =
	"REXLIB_PARALLEL_GRAIN_SIZE";

std::size_t read_parallel_grain_size()
{
	std::size_t result = REXLIB_PARALLEL_GRAIN_SIZE;

	const char *const environment_variable =
		std::getenv(grain_size_environment_variable);
	if (environment_variable)
	{
		char *end = nullptr;
		const auto parsed = std::strtoul(environment_variable, &end, 10);
		if (end != environment_variable && *end == '\0' && parsed > 0)
		{
			result = static_cast<std::size_t>(parsed);
		}
		else
		{
			REXLIB_LOG_WARN(
				"Ignoring {}=\"{}\": expected a positive integer.",
				grain_size_environment_variable,
				environment_variable
			);
		}
	}

	return result;
}

} // anonymous namespace

std::size_t get_parallel_grain_size() noexcept
{
	// Read once rather than once per loop. The environment does not change
	// under a running process in any way this should follow, and every loop
	// of the backend asks for this every time it runs.
	static const std::size_t result = read_parallel_grain_size();
	return result;
}

std::size_t grain_for_cost(std::size_t cost_per_iteration) noexcept
{
	const auto budget = get_parallel_grain_size();
	if (cost_per_iteration < 2)
	{
		return budget;
	}

	// An iteration costing more than the whole budget is still worth handing
	// over one at a time, which is what a batch of matrix products wants.
	return std::max<std::size_t>(budget / cost_per_iteration, 1);
}

bool should_split_inner_space(
	std::size_t outer_count,
	std::size_t inner_count,
	std::size_t workers
) noexcept
{
	return should_split_inner_space(
		outer_count,
		inner_count,
		workers,
		inner_count
	);
}

bool should_split_inner_space(
	std::size_t outer_count,
	std::size_t inner_count,
	std::size_t workers,
	std::size_t outer_cost
) noexcept
{
	return
		workers > 1 &&
		outer_count > 0 &&
		outer_count < 2*workers &&
		inner_count >= 2*workers &&
		outer_count*outer_cost >= get_parallel_grain_size();
}

std::size_t count_inner_chunks(
	std::size_t outer_count,
	std::size_t inner_count,
	std::size_t workers
) noexcept
{
	const auto grains = outer_count*inner_count / get_parallel_grain_size();
	const auto chunks = std::min(std::min(inner_count, workers), grains);
	return std::max<std::size_t>(chunks, 1);
}

} // namespace cpu
} // namespace rexlib
