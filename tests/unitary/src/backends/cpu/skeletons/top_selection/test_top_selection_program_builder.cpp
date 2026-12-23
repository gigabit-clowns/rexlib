// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/top_selection/top_selection_program_builder.hpp> // editorconfig-checker-disable-line

#include <rexlib/backends/cpu/hardware/cpu_command_queue.hpp>
#include <backends/cpu/numerical/branchless_ordering.hpp>
#include <core/hardware/host_memory/host_buffer.hpp>

#include <rexlib/backends/portable/numerical/ordering.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/parameters/axis_element_count.hpp>
#include <rexlib/ops/sorting/top_k_operation.hpp>

#include "../../hardware/mock/serial_pool.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

struct larger_first
{
	template <typename Value>
	bool operator()(const Value &x, const Value &y) const noexcept
	{
		return portable::exceeds(x, y);
	}

	template <typename Value>
	bool branchless(const Value &x, const Value &y) const noexcept
	{
		return exceeds_branchless(x, y);
	}
};

// The builder accepts single precision alone, so that the test instantiates
// the program for one element type.
template <typename... Types>
struct float32_only : std::is_same<std::tuple<Types...>, std::tuple<float>>
{
};

using largest_builder = top_selection_program_builder<
	ops::top_k_operation,
	larger_first,
	float32_only
>;
using selection_type =
	std::pair<std::vector<float>, std::vector<std::int64_t>>;

operand_descriptor describe(
	const std::vector<std::size_t> &extents,
	numerical_type type = numerical_type::float32
)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		type,
		nullptr
	);
}

ops::top_k_operation make_operation(std::size_t axis, std::size_t count)
{
	return ops::top_k_operation(
		ops::axis_element_count(ops::axis_list{ axis }, count)
	);
}

template <typename Element>
std::vector<Element> read_elements(const host_buffer &buffer, std::size_t count)
{
	const auto *data = static_cast<const Element*>(buffer.get_host_ptr());
	return std::vector<Element>(data, data + count);
}

// Build the program selecting the largest elements along an axis and
// execute it on the values.
selection_type select_largest(
	std::size_t axis,
	std::size_t kept_count,
	const std::vector<std::size_t> &extents,
	const std::vector<float> &values,
	thread_pool &pool
)
{
	auto kept_extents = extents;
	kept_extents[axis] = kept_count;
	const std::vector<operand_descriptor> outputs = {
		describe(kept_extents),
		describe(kept_extents, numerical_type::int64)
	};
	const std::vector<operand_descriptor> inputs = { describe(extents) };
	const largest_builder builder;
	cpu_command_queue queue(get_serial_pool());
	const auto program = builder.build(
		make_operation(axis, kept_count),
		make_span(outputs),
		make_span(inputs),
		queue,
		nullptr
	);
	REQUIRE( program != nullptr );

	const auto input = std::make_shared<host_buffer>(
		values.size() * sizeof(float),
		alignof(float)
	);
	std::copy(
		values.begin(),
		values.end(),
		static_cast<float*>(input->get_host_ptr())
	);
	const auto kept_element_count =
		values.size() / extents[axis] * kept_count;
	const auto kept_values = std::make_shared<host_buffer>(
		kept_element_count * sizeof(float),
		alignof(float)
	);
	const auto kept_indices = std::make_shared<host_buffer>(
		kept_element_count * sizeof(std::int64_t),
		alignof(std::int64_t)
	);
	const std::vector<std::shared_ptr<buffer>> output_operands {
		kept_values,
		kept_indices
	};
	const std::vector<std::shared_ptr<const buffer>> input_operands {
		input
	};
	const std::vector<std::shared_ptr<buffer>> scratch_operands;
	const std::vector<content_stamp> input_stamps(input_operands.size());
	dynamic_cast<cpu_program&>(*program).execute(
		make_span(output_operands),
		make_span(input_operands),
		make_span(input_stamps),
		make_span(scratch_operands),
		pool
	);

	return selection_type(
		read_elements<float>(*kept_values, kept_element_count),
		read_elements<std::int64_t>(*kept_indices, kept_element_count)
	);
}

} // anonymous namespace

TEST_CASE(
	"top_selection_program_builder should report its target operation id",
	"[top_selection_program_builder]"
)
{
	const largest_builder builder;

	CHECK(
		builder.get_operation_id() ==
		operation_id::of<ops::top_k_operation>()
	);
}

TEST_CASE(
	"top_selection_program_builder should select along the axis the "
	"operation names",
	"[top_selection_program_builder]"
)
{
	// Two rows of three elements.
	const std::vector<float> values = { 4, 9, 6, 8, 2, 7 };
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	SECTION( "the last axis" )
	{
		const auto selection = select_largest(1, 2, { 2, 3 }, values, pool);

		CHECK( selection.first == std::vector<float>{ 9, 6, 8, 7 } );
		CHECK( selection.second == std::vector<std::int64_t>{ 1, 2, 0, 2 } );
	}

	SECTION( "the first axis" )
	{
		const auto selection = select_largest(0, 1, { 2, 3 }, values, pool);

		CHECK( selection.first == std::vector<float>{ 8, 9, 7 } );
		CHECK( selection.second == std::vector<std::int64_t>{ 1, 0, 1 } );
	}
}

TEST_CASE(
	"top_selection_program_builder should select slabs along an axis that "
	"is not the most local one",
	"[top_selection_program_builder]"
)
{
	// Three rows of 256 elements: more than the smallest slab. The row an
	// element is largest in turns with its column.
	std::vector<float> values(3 * 256);
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		const auto row = i / 256;
		const auto column = i % 256;
		values[i] = static_cast<float>((row + column) % 3);
	}

	const auto selection =
		select_largest(0, 2, { 3, 256 }, values, *get_serial_pool());

	for (std::size_t column = 0; column < 256; ++column)
	{
		const auto best = (2 + 2 * column) % 3;
		const auto next = (1 + 2 * column) % 3;
		REQUIRE( selection.first[column] == 2.0F );
		REQUIRE( selection.first[256 + column] == 1.0F );
		REQUIRE(
			selection.second[column] == static_cast<std::int64_t>(best)
		);
		REQUIRE(
			selection.second[256 + column] ==
			static_cast<std::int64_t>(next)
		);
	}
}

TEST_CASE(
	"top_selection_program_builder should decline the element types its "
	"support predicate rejects",
	"[top_selection_program_builder]"
)
{
	const largest_builder builder;
	const auto operation = make_operation(0, 2);
	cpu_command_queue queue(get_serial_pool());
	const std::vector<operand_descriptor> outputs = {
		describe({ 2 }, numerical_type::float64),
		describe({ 2 }, numerical_type::int64)
	};
	const std::vector<operand_descriptor> inputs = {
		describe({ 4 }, numerical_type::float64)
	};

	CHECK(
		builder.get_suitability(
			operation, make_span(outputs), make_span(inputs), queue
		) == backend_priority::unsupported
	);
}
