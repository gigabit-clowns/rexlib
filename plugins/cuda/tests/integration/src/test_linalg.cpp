// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "differential/check_agreement.hpp"
#include "differential/differential_case.hpp"
#include "differential/differential_run.hpp"
#include "differential/notable_values.hpp"
#include "differential/operand_placement.hpp"
#include "differential/output_placement.hpp"
#include "differential/placement_assignment.hpp"
#include "differential/placement_sweep.hpp"
#include "differential/value_domain.hpp"
#include "linalg/cross_tolerance.hpp"
#include "reduction/vecdot_tolerance.hpp"
#include "test_fixture.hpp"

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operand_specification.hpp>
#include <rexlib/core/operation/operation_signature.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/linalg/cross_operation.hpp>
#include <rexlib/ops/linalg/vecdot_operation.hpp>
#include <rexlib/ops/parameters/axis_list.hpp>
#include <rexlib/ops/parameters/axis_selection.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using rexlib::cuda::differential_case;
using rexlib::cuda::differential_run;
using rexlib::cuda::operand_placement;
using rexlib::cuda::output_placement;
using rexlib::cuda::placement_assignment;
using rexlib::cuda::value_domain;

namespace
{

using placement_layout = operand_placement::layout;
using placement_memory = operand_placement::memory;
using shape_type = std::vector<std::size_t>;

/// The memories of the device's context.
const std::vector<placement_memory> device_memories = {
	placement_memory::device,
	placement_memory::host,
};

/// A contraction: the extents of each operand, and the axis contracted,
/// of the larger rank.
struct contraction
{
	shape_type left;
	shape_type right;
	std::size_t axis;
};

/// A contraction of large operands, in one layout.
struct large_contraction
{
	contraction shapes;
	placement_layout layout;
};

/// The types vecdot takes, from its signature.
std::vector<numerical_type> list_admitted_types()
{
	const ops::vecdot_operation operation(ops::axis_list{ 0 }, false);
	std::vector<numerical_type> result;
	for (std::size_t value = 0;
		value < static_cast<std::size_t>(numerical_type::count); ++value)
	{
		const auto type = static_cast<numerical_type>(value);
		std::vector<operand_specification> outputs(1);
		std::vector<operand_specification> inputs = {
			operand_specification({ 2 }, type),
			operand_specification({ 2 }, type),
		};
		try
		{
			operation.get_signature().deduce(
				operation.get_descriptor(),
				make_span(outputs),
				make_span(inputs)
			);
		}
		catch (const std::invalid_argument&)
		{
			continue;
		}
		result.push_back(type);
	}
	return result;
}

/// The case of a contraction of two operands of a type.
differential_case make_case(
	numerical_type type,
	const contraction &shapes,
	const value_domain &domain
)
{
	return differential_case(
		std::make_shared<ops::vecdot_operation>(
			ops::axis_list{ shapes.axis },
			false
		),
		{
			operand_specification(shapes.left, type),
			operand_specification(shapes.right, type),
		},
		{ domain, domain },
		{ cuda::make_vecdot_tolerance(type, shapes.axis) }
	);
}

/// The assignment of every operand in a layout, in device memory.
placement_assignment place_uniformly(
	const differential_case &test,
	placement_layout layout
)
{
	return cuda::make_uniform_assignment(
		test,
		operand_placement(layout, placement_memory::device)
	);
}

/// Check that every contraction agrees for every type vecdot takes, with
/// the assignments a maker gives for each case.
template <typename MakeAssignments>
void check_contractions(
	const differential_run &runner,
	const std::vector<numerical_type> &types,
	const std::vector<contraction> &contractions,
	const value_domain &domain,
	MakeAssignments make_assignments
)
{
	std::uint64_t seed = 1;
	for (const auto type : types)
	{
		INFO( to_string(type) );
		std::size_t compared = 0;
		for (const auto &shapes : contractions)
		{
			const auto test = make_case(type, shapes, domain);
			const auto assignments = make_assignments(test);
			compared += cuda::check_agreement(
				runner,
				test,
				make_span(assignments),
				seed
			);
			seed += assignments.size();
		}

		CHECK( compared > 0 );
	}
}

/// The types cross takes, from its signature.
std::vector<numerical_type> list_cross_types()
{
	const ops::cross_operation operation(
		ops::axis_selection(ops::axis_list{ 0 })
	);
	std::vector<numerical_type> result;
	for (std::size_t value = 0;
		value < static_cast<std::size_t>(numerical_type::count); ++value)
	{
		const auto type = static_cast<numerical_type>(value);
		std::vector<operand_specification> outputs(1);
		std::vector<operand_specification> inputs = {
			operand_specification({ 3 }, type),
			operand_specification({ 3 }, type),
		};
		try
		{
			operation.get_signature().deduce(
				operation.get_descriptor(),
				make_span(outputs),
				make_span(inputs)
			);
		}
		catch (const std::invalid_argument&)
		{
			continue;
		}
		result.push_back(type);
	}
	return result;
}

/// The case of a cross product of two operands of a type, along the axis
/// of the components, of the larger rank.
differential_case make_cross_case(
	numerical_type type,
	const contraction &shapes,
	const value_domain &domain
)
{
	return differential_case(
		std::make_shared<ops::cross_operation>(
			ops::axis_selection(ops::axis_list{ shapes.axis })
		),
		{
			operand_specification(shapes.left, type),
			operand_specification(shapes.right, type),
		},
		{ domain, domain },
		{ cuda::make_cross_tolerance(type, shapes.axis) }
	);
}

/// Check that every cross product agrees for every type cross takes, with
/// the assignments a maker gives for each case.
template <typename MakeAssignments>
void check_cross_products(
	const differential_run &runner,
	const std::vector<contraction> &products,
	const value_domain &domain,
	MakeAssignments make_assignments
)
{
	std::uint64_t seed = 1;
	for (const auto type : list_cross_types())
	{
		INFO( to_string(type) );
		std::size_t compared = 0;
		for (const auto &shapes : products)
		{
			const auto test = make_cross_case(type, shapes, domain);
			const auto assignments = make_assignments(test);
			compared += cuda::check_agreement(
				runner,
				test,
				make_span(assignments),
				seed
			);
			seed += assignments.size();
		}

		CHECK( compared > 0 );
	}
}

} // anonymous namespace

TEST_CASE(
	"vecdot should take the arithmetic types",
	"[cuda][linalg][vecdot]"
)
{
	// The four signed and four unsigned integers, three floating point and
	// three complex types.
	CHECK( list_admitted_types().size() == 14 );
}

TEST_CASE(
	"vecdot should agree with the CPU on every type, along every axis and "
	"broadcast, wherever its operands lie",
	"[cuda][linalg][vecdot]"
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
	const std::vector<contraction> contractions = {
		// Equal stacks, along the last axis, the first and a middle one.
		{ { 5, 4 }, { 5, 4 }, 1 },
		{ { 5, 4 }, { 5, 4 }, 0 },
		{ { 6, 5, 4 }, { 6, 5, 4 }, 1 },
		// A vector broadcast on either side, and a stack of lower rank.
		{ { 6, 5, 4 }, { 4 }, 2 },
		{ { 4 }, { 6, 5, 4 }, 2 },
		{ { 6, 5, 4 }, { 5, 4 }, 1 },
		// The batch broadcast in both directions.
		{ { 6, 1, 4 }, { 1, 5, 4 }, 2 },
		// One pair, two pairs and long lines.
		{ { 5, 1 }, { 5, 1 }, 1 },
		{ { 5, 2 }, { 5, 2 }, 1 },
		{ { 3, 1000 }, { 3, 1000 }, 1 },
		{ { 1000, 3 }, { 1000, 3 }, 0 },
	};
	check_contractions(
		runner,
		list_admitted_types(),
		contractions,
		value_domain(),
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"vecdot should agree with the CPU over an axis without elements",
	"[cuda][linalg][vecdot]"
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
	const std::vector<contraction> contractions = {
		// Zeros, one per row.
		{ { 3, 0 }, { 3, 0 }, 1 },
		{ { 0 }, { 0 }, 0 },
		// No output at all.
		{ { 0, 3 }, { 0, 3 }, 1 },
	};
	check_contractions(
		runner,
		list_admitted_types(),
		contractions,
		value_domain(),
		[] (const differential_case &test)
		{
			return std::vector<placement_assignment>{
				place_uniformly(test, placement_layout::contiguous),
				place_uniformly(test, placement_layout::strided),
			};
		}
	);
}

TEST_CASE(
	"vecdot should agree with the CPU on notable values",
	"[cuda][linalg][vecdot]"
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
	const auto domain = value_domain::make_notable();
	std::uint64_t seed = 1;
	for (const auto type : list_admitted_types())
	{
		INFO( to_string(type) );
		// The notable values repeat along each operand in row-major order,
		// so with a line of one pair every value of the left meets every
		// value of the right, and longer lines add those products to
		// others.
		const auto count = cuda::count_notable_values(type, domain);
		std::size_t compared = 0;
		for (const std::size_t length : { 1, 2, 3 })
		{
			INFO( "lines of " << length );
			const auto test = make_case(
				type,
				{ { count, 1, length }, { 1, count, length }, 2 },
				domain
			);
			const std::vector<placement_assignment> assignments = {
				place_uniformly(test, placement_layout::contiguous),
			};
			compared +=
				cuda::check_agreement(runner, test, make_span(assignments), seed);
			seed += assignments.size();
		}

		CHECK( compared > 0 );
	}
}

TEST_CASE(
	"vecdot should agree with the CPU on large arrays",
	"[cuda][linalg][vecdot]"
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
	// Signs, whose products are signs, so that every fold is exact on both
	// sides and the comparison is: the magnitude of a part stays within
	// 2^24, which for a complex type, two products a part, halves the
	// longest line.
	const auto domain = value_domain::make_signs();
	const std::vector<numerical_type> types = {
		numerical_type::int8,
		numerical_type::int32,
		numerical_type::float16,
		numerical_type::float32,
		numerical_type::float64,
		numerical_type::complex_float32,
	};

	std::uint64_t seed = 1;
	for (const auto type : types)
	{
		INFO( to_string(type) );
		const std::size_t longest =
			get_category(type) == numerical_type_category::complex ?
				std::size_t(1) << 23 :
				std::size_t(1) << 24;
		const std::vector<large_contraction> contractions = {
			// Many outputs, each of a short line.
			{ { { 1U << 22, 4 }, { 1U << 22, 4 }, 1 }, placement_layout::contiguous },
			// Few outputs, each of a long line split across a merge.
			{ { { 1U << 22, 4 }, { 1U << 22, 4 }, 0 }, placement_layout::contiguous },
			// One output of the longest line, contiguous and strided.
			{ { { longest }, { longest }, 0 }, placement_layout::contiguous },
			{ { { longest }, { longest }, 0 }, placement_layout::strided },
			// Lines shared out over a block, against a broadcast vector.
			{ { { 16, 8192 }, { 8192 }, 1 }, placement_layout::contiguous },
			{ { { 4096, 64 }, { 64 }, 1 }, placement_layout::transposed },
		};
		std::size_t compared = 0;
		for (const auto &large : contractions)
		{
			const auto test = make_case(type, large.shapes, domain);
			const std::vector<placement_assignment> assignments = {
				place_uniformly(test, large.layout),
			};
			compared +=
				cuda::check_agreement(runner, test, make_span(assignments), seed);
			seed += assignments.size();
		}

		CHECK( compared == contractions.size() );
	}
}

TEST_CASE(
	"cross should take the arithmetic types",
	"[cuda][linalg][cross]"
)
{
	// The four signed and four unsigned integers, three floating point and
	// three complex types.
	CHECK( list_cross_types().size() == 14 );
}

TEST_CASE(
	"cross should agree with the CPU on every type, along every axis and "
	"broadcast, wherever its operands lie",
	"[cuda][linalg][cross]"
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
	const std::vector<contraction> products = {
		// Equal stacks, along the last axis, the first and a middle one.
		{ { 5, 3 }, { 5, 3 }, 1 },
		{ { 3, 5 }, { 3, 5 }, 0 },
		{ { 4, 3, 2 }, { 4, 3, 2 }, 1 },
		// One pair of vectors.
		{ { 3 }, { 3 }, 0 },
		// A vector broadcast on either side, and a stack of lower rank.
		{ { 6, 5, 3 }, { 3 }, 2 },
		{ { 3 }, { 6, 5, 3 }, 2 },
		{ { 6, 5, 3 }, { 5, 3 }, 2 },
		{ { 2, 3, 5 }, { 3, 5 }, 1 },
		// The batch broadcast in both directions.
		{ { 6, 1, 3 }, { 1, 5, 3 }, 2 },
		// Many vectors, contiguous along their components or apart.
		{ { 1000, 3 }, { 1000, 3 }, 1 },
		{ { 3, 1000 }, { 3, 1000 }, 0 },
	};
	check_cross_products(
		runner,
		products,
		value_domain(),
		[] (const differential_case &test)
		{
			return cuda::make_layout_sweep(test, make_span(device_memories));
		}
	);
}

TEST_CASE(
	"cross should agree with the CPU when its result is written over either "
	"input",
	"[cuda][linalg][cross]"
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
	// Each thread reads both vectors before it writes the result, so a
	// result written over an input is that of a fresh output, as on the
	// CPU.
	const std::vector<contraction> products = {
		{ { 1000, 3 }, { 1000, 3 }, 1 },
		{ { 3, 1000 }, { 3, 1000 }, 0 },
		{ { 4, 3, 5 }, { 4, 3, 5 }, 1 },
	};
	const std::vector<placement_layout> layouts = {
		placement_layout::contiguous,
		placement_layout::strided,
		placement_layout::transposed,
	};
	check_cross_products(
		runner,
		products,
		value_domain(),
		[&layouts] (const differential_case& /*test*/)
		{
			std::vector<placement_assignment> assignments;
			for (const auto layout : layouts)
			{
				const operand_placement placement(
					layout,
					placement_memory::device
				);
				for (const std::size_t input : { 0, 1 })
				{
					assignments.emplace_back(
						std::vector<output_placement>{
							output_placement::make_on_input(input)
						},
						std::vector<operand_placement>{ placement, placement }
					);
				}
			}
			return assignments;
		}
	);
}

TEST_CASE(
	"cross should agree with the CPU over a batch without elements",
	"[cuda][linalg][cross]"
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
	const std::vector<contraction> products = {
		{ { 0, 3 }, { 0, 3 }, 1 },
		{ { 3, 0 }, { 3, 0 }, 0 },
	};
	check_cross_products(
		runner,
		products,
		value_domain(),
		[] (const differential_case &test)
		{
			return std::vector<placement_assignment>{
				place_uniformly(test, placement_layout::contiguous),
				place_uniformly(test, placement_layout::strided),
			};
		}
	);
}

TEST_CASE(
	"cross should agree with the CPU on notable values",
	"[cuda][linalg][cross]"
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
	const auto domain = value_domain::make_notable();
	std::uint64_t seed = 1;
	for (const auto type : list_cross_types())
	{
		INFO( to_string(type) );
		// The notable values repeat along each operand in row-major order,
		// so every vector of the left meets every vector of the right, and
		// every value of either meets several of the other.
		const auto count = cuda::count_notable_values(type, domain);
		const auto test = make_cross_case(
			type,
			{ { count, 1, 3 }, { 1, count, 3 }, 2 },
			domain
		);
		const std::vector<placement_assignment> assignments = {
			place_uniformly(test, placement_layout::contiguous),
			place_uniformly(test, placement_layout::transposed),
		};
		const auto compared =
			cuda::check_agreement(runner, test, make_span(assignments), seed);
		seed += assignments.size();

		CHECK( compared > 0 );
	}
}
