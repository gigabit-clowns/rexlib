// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/sort/sort_program_builder.hpp>

#include <backends/cpu/numerical/branchless_ordering.hpp>
#include <backends/cpu/skeletons/sort/position_sort_entry.hpp>
#include <core/hardware/host_memory/host_buffer.hpp>

#include <rexlib/backends/cpu/hardware/cpu_command_queue.hpp>
#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/parameters/axis_selection.hpp>
#include <rexlib/ops/sorting/argsort_operation.hpp>

#include "../../hardware/mock/serial_pool.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <tuple>
#include <type_traits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

struct smaller_first
{
	template <typename Value>
	bool branchless(const Value &x, const Value &y) const noexcept
	{
		return exceeds_branchless(y, x);
	}
};

// The builder accepts single precision alone, so that the test instantiates
// the program for one element type.
template <typename... Types>
struct float32_only : std::is_same<std::tuple<Types...>, std::tuple<float>>
{
};

using argsort_builder = sort_program_builder<
	ops::argsort_operation,
	smaller_first,
	position_sort_entry,
	float32_only
>;

operand_descriptor describe(
	const std::vector<std::size_t> &extents,
	numerical_type type
)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		type,
		nullptr
	);
}

ops::argsort_operation make_operation(std::size_t axis)
{
	return ops::argsort_operation(
		ops::axis_selection(ops::axis_list{ axis })
	);
}

// Build the program locating the elements of an array along an axis and
// execute it on the values.
std::vector<std::int64_t> locate(
	std::size_t axis,
	const std::vector<std::size_t> &extents,
	const std::vector<float> &values,
	thread_pool &pool
)
{
	const auto output = describe(extents, numerical_type::int64);
	const auto input = describe(extents, numerical_type::float32);
	const argsort_builder builder;
	cpu_command_queue queue(get_serial_pool());
	const auto program = builder.build(
		make_operation(axis),
		make_span(&output, 1),
		make_span(&input, 1),
		queue,
		nullptr
	);
	REQUIRE( program != nullptr );

	const auto source = std::make_shared<host_buffer>(
		values.size() * sizeof(float),
		alignof(float)
	);
	std::copy(
		values.begin(),
		values.end(),
		static_cast<float*>(source->get_host_ptr())
	);
	const auto positions = std::make_shared<host_buffer>(
		values.size() * sizeof(std::int64_t),
		alignof(std::int64_t)
	);
	const std::vector<std::shared_ptr<buffer>> output_operands { positions };
	const std::vector<std::shared_ptr<const buffer>> input_operands { source };
	const std::vector<std::shared_ptr<buffer>> scratch_operands;
	const std::vector<content_stamp> input_stamps(input_operands.size());
	dynamic_cast<cpu_program&>(*program).execute(
		make_span(output_operands),
		make_span(input_operands),
		make_span(input_stamps),
		make_span(scratch_operands),
		pool
	);

	const auto *data =
		static_cast<const std::int64_t*>(positions->get_host_ptr());
	return std::vector<std::int64_t>(data, data + values.size());
}

} // anonymous namespace

TEST_CASE(
	"sort_program_builder should report its target operation id",
	"[sort_program_builder]"
)
{
	const argsort_builder builder;

	CHECK(
		builder.get_operation_id() ==
		operation_id::of<ops::argsort_operation>()
	);
}

TEST_CASE(
	"sort_program_builder should sort along the axis the operation names",
	"[sort_program_builder]"
)
{
	// Two rows of three elements.
	const std::vector<float> values = { 4, 9, 6, 8, 2, 7 };
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	CHECK(
		locate(1, { 2, 3 }, values, pool) ==
		std::vector<std::int64_t>{ 0, 2, 1, 1, 2, 0 }
	);
	CHECK(
		locate(0, { 2, 3 }, values, pool) ==
		std::vector<std::int64_t>{ 0, 1, 0, 1, 0, 1 }
	);
}

TEST_CASE(
	"sort_program_builder should plan line by line along any axis",
	"[sort_program_builder]"
)
{
	const std::vector<std::size_t> extents = { 3, 256 };
	const auto output = describe(extents, numerical_type::int64);
	const auto input = describe(extents, numerical_type::float32);
	const argsort_builder builder;

	const auto plan = builder.make_plan(
		make_operation(0),
		make_span(&output, 1),
		make_span(&input, 1)
	);

	CHECK( plan.get_slab_count() == 1 );
	CHECK( plan.get_batch_layout().compute_element_count() == 256 );
	CHECK( plan.get_axis_extent(1) == 3 );
}

TEST_CASE(
	"sort_program_builder should decline the element types its support "
	"predicate rejects",
	"[sort_program_builder]"
)
{
	const argsort_builder builder;
	const auto operation = make_operation(0);
	cpu_command_queue queue(get_serial_pool());
	const auto output = describe({ 4 }, numerical_type::int64);
	const auto input = describe({ 4 }, numerical_type::float64);

	CHECK(
		builder.get_suitability(
			operation, make_span(&output, 1), make_span(&input, 1), queue
		) == backend_priority::unsupported
	);
}
