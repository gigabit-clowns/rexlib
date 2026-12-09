// SPDX-License-Identifier: GPL-3.0-only

#include "check_agreement.hpp"

#include <catch2/catch_test_macros.hpp>

namespace rexlib
{
namespace cuda
{

std::size_t check_agreement(
	const differential_run &runner,
	const differential_case &test,
	span<const placement_assignment> assignments,
	std::uint64_t seed
)
{
	std::size_t result = 0;
	for (std::size_t i = 0; i < assignments.size(); ++i)
	{
		const auto run_seed = seed + i;
		const auto outcome = runner.run(test, assignments[i], run_seed);
		result += outcome.get_kind() == differential_outcome::kind::compared ?
			1 : 0;

		INFO( test.describe() );
		INFO( assignments[i].describe() );
		INFO( "seed " << run_seed );
		INFO( outcome.describe() );
		CHECK( outcome.agrees() );
	}

	return result;
}

} // namespace cuda
} // namespace rexlib
