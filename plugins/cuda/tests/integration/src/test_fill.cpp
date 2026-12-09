// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/check_agreement.hpp"
#include "differential/differential_case.hpp"
#include "differential/differential_run.hpp"
#include "differential/operand_placement.hpp"
#include "differential/placement_assignment.hpp"
#include "differential/placement_sweep.hpp"
#include "differential/tolerance.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/assignment/fill_operation.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_case;
using rexlib::cuda::differential_run;
using rexlib::cuda::operand_placement;
using rexlib::cuda::placement_assignment;

namespace
{

using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;

constexpr auto type_count = static_cast<std::size_t>(numerical_type::count);

/// The memories of the device's context; fill does not reach the CPU's.
const std::vector<placement_memory> device_memories = {
	placement_memory::device,
	placement_memory::host,
};

/// Make the case of a fill of an array of a type with 3.75, which each type
/// converts: truncated to an integer, true for a boolean, exact in half
/// precision.
differential_case make_fill_case(
	numerical_type type,
	const std::vector<std::size_t> &extents
)
{
	return differential_case(
		std::make_shared<ops::fill_operation>(scalar_value(3.75)),
		{ operand_specification(extents, type) },
		{},
		{},
		{ cuda::tolerance() }
	);
}

} // anonymous namespace

TEST_CASE(
	"fill should set the elements a view reaches as the CPU does, in page "
	"locked and in device memory",
	"[cuda][fill]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	const std::vector<std::vector<std::size_t>> shapes = {
		{},
		{ 0, 4 },
		{ 3, 5 },
		{ 4, 3, 5 },
	};
	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (std::size_t type = 0; type < type_count; ++type)
	{
		for (const auto &extents : shapes)
		{
			const auto test =
				make_fill_case(static_cast<numerical_type>(type), extents);
			const auto assignments =
				cuda::make_layout_sweep(test, make_span(device_memories));

			compared += cuda::check_agreement(
				runner,
				test,
				make_span(assignments),
				seed
			);
			seed += assignments.size();
		}
	}

	CHECK( compared > 0 );
}

TEST_CASE(
	"fill should agree with the CPU on arrays that fill the grid and on axes "
	"beyond a kernel's",
	"[cuda][fill]"
)
{
	const cuda::cuda_fixture fixture;
	if (!fixture.has_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const differential_run runner(
		fixture.get_cpu_context(),
		fixture.get_context()
	);
	// More elements than the grid of a launch has threads, so that a thread
	// takes several; and more axes than a kernel walks, none of which merge
	// when they alternate, so that the host walks the rest.
	const std::vector<std::size_t> long_extents = { std::size_t(1) << 17 };
	const std::vector<std::size_t> deep_extents(17, 2);
	const std::vector<numerical_type> types = {
		numerical_type::boolean,
		numerical_type::float16,
		numerical_type::int32,
		numerical_type::float64,
		numerical_type::complex_float64,
	};
	std::uint64_t seed = 1;
	std::size_t compared = 0;
	for (const auto type : types)
	{
		const auto long_test = make_fill_case(type, long_extents);
		std::vector<placement_assignment> long_assignments;
		const auto deep_test = make_fill_case(type, deep_extents);
		std::vector<placement_assignment> deep_assignments;
		for (const auto memory : device_memories)
		{
			long_assignments.push_back(
				cuda::make_uniform_assignment(
					long_test,
					operand_placement(placement_layout::contiguous, memory)
				)
			);
			long_assignments.push_back(
				cuda::make_uniform_assignment(
					long_test,
					operand_placement(placement_layout::strided, memory)
				)
			);
			deep_assignments.push_back(
				cuda::make_uniform_assignment(
					deep_test,
					operand_placement(placement_layout::alternating, memory)
				)
			);
		}

		compared += cuda::check_agreement(
			runner,
			long_test,
			make_span(long_assignments),
			seed
		);
		seed += long_assignments.size();
		compared += cuda::check_agreement(
			runner,
			deep_test,
			make_span(deep_assignments),
			seed
		);
		seed += deep_assignments.size();
	}

	CHECK( compared > 0 );
}
