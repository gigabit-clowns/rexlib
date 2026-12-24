// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/scatter/scatter_program_builder.hpp>

#include <core/hardware/host_memory/host_buffer.hpp>
#include <rexlib/backends/cpu/hardware/cpu_command_queue.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/indexing/add_along_axis_operation.hpp>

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

using shape_type = std::vector<std::size_t>;

// The builder accepts single precision alone, so that the test instantiates
// the program for one element type.
template <typename... Types>
struct float32_only : std::is_same<std::tuple<Types...>, std::tuple<float>>
{
};

using sum_scatter_builder = scatter_program_builder<
	ops::add_along_axis_operation,
	portable::sum_reducer,
	float32_only
>;

operand_descriptor describe(const shape_type &shape, numerical_type type)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(shape)),
		type,
		nullptr
	);
}

template <typename T>
std::shared_ptr<host_buffer> make_buffer(const std::vector<T> &values)
{
	const auto result = std::make_shared<host_buffer>(
		values.size() * sizeof(T),
		alignof(T)
	);
	std::copy(
		values.begin(),
		values.end(),
		static_cast<T*>(result->get_host_ptr())
	);
	return result;
}

// Build the program that adds along an axis and execute it on the values.
std::vector<float> add_along(
	std::size_t axis,
	const shape_type &value_shape,
	const std::vector<float> &value,
	const shape_type &addend_shape,
	const std::vector<std::int64_t> &positions,
	const std::vector<float> &addends,
	thread_pool &pool
)
{
	const std::vector<operand_descriptor> outputs = {
		describe(value_shape, numerical_type::float32)
	};
	const std::vector<operand_descriptor> inputs = {
		describe(value_shape, numerical_type::float32),
		describe(addend_shape, numerical_type::int64),
		describe(addend_shape, numerical_type::float32)
	};
	const sum_scatter_builder builder;
	cpu_command_queue queue(get_serial_pool());
	const auto program = builder.build(
		ops::add_along_axis_operation(ops::axis_list{ axis }),
		make_span(outputs),
		make_span(inputs),
		queue,
		nullptr
	);
	REQUIRE( program != nullptr );

	const auto result =
		make_buffer(std::vector<float>(value.size(), -1.0F));
	const std::vector<std::shared_ptr<buffer>> output_operands { result };
	const std::vector<std::shared_ptr<const buffer>> input_operands {
		make_buffer(value),
		make_buffer(positions),
		make_buffer(addends)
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

	const auto *data = static_cast<const float*>(result->get_host_ptr());
	return std::vector<float>(data, data + value.size());
}

} // anonymous namespace

TEST_CASE(
	"scatter_program_builder should report its target operation id",
	"[scatter_program_builder]"
)
{
	const sum_scatter_builder builder;

	CHECK(
		builder.get_operation_id() ==
		operation_id::of<ops::add_along_axis_operation>()
	);
}

TEST_CASE(
	"scatter_program_builder should accumulate along the axis the operation "
	"names",
	"[scatter_program_builder]"
)
{
	const std::vector<float> value = { 1, 2, 3, 4, 5, 6 };
	const std::vector<std::int64_t> positions = { 1, 0, 1, -2 };
	const std::vector<float> addends = { 10, 20, 30, 40 };
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	CHECK(
		add_along(1, { 2, 3 }, value, { 2, 2 }, positions, addends, pool) ==
		std::vector<float>{ 21, 12, 3, 4, 75, 6 }
	);
	CHECK(
		add_along(0, { 3, 2 }, value, { 2, 2 }, positions, addends, pool) ==
		std::vector<float>{ 1, 22, 43, 44, 5, 6 }
	);
}

TEST_CASE(
	"scatter_program_builder should accumulate slabs along an axis that is "
	"not the most local one",
	"[scatter_program_builder]"
)
{
	// Rows of 256 elements: more than the smallest slab. Row j of the
	// addends goes to row j mod 2, so row 0 gets j = 0 and 2 and row 1 gets
	// j = 1.
	const std::size_t columns = 256;
	const std::vector<float> value(2 * columns, 0.5F);
	std::vector<std::int64_t> positions(3 * columns);
	std::vector<float> addends(3 * columns);
	for (std::size_t i = 0; i < addends.size(); ++i)
	{
		positions[i] = static_cast<std::int64_t>(i / columns % 2);
		addends[i] = static_cast<float>(i);
	}

	const auto result = add_along(
		0,
		{ 2, columns },
		value,
		{ 3, columns },
		positions,
		addends,
		*get_serial_pool()
	);

	for (std::size_t i = 0; i < columns; ++i)
	{
		const auto column = static_cast<float>(i);
		REQUIRE( result[i] == 0.5F + 2.0F * column + 512.0F );
		REQUIRE( result[columns + i] == 0.5F + column + 256.0F );
	}
}

TEST_CASE(
	"scatter_program_builder should decline the element types its support "
	"predicate rejects",
	"[scatter_program_builder]"
)
{
	const sum_scatter_builder builder;
	const ops::add_along_axis_operation operation(ops::axis_list{ 0 });
	cpu_command_queue queue(get_serial_pool());
	const std::vector<operand_descriptor> outputs = {
		describe({ 4 }, numerical_type::float64)
	};
	const std::vector<operand_descriptor> inputs = {
		describe({ 4 }, numerical_type::float64),
		describe({ 2 }, numerical_type::int64),
		describe({ 2 }, numerical_type::float64)
	};

	CHECK(
		builder.get_suitability(
			operation, make_span(outputs), make_span(inputs), queue
		) == backend_priority::unsupported
	);
}
