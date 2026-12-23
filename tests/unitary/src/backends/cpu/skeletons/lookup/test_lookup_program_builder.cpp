// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/lookup/lookup_program_builder.hpp>

#include <rexlib/backends/cpu/hardware/cpu_command_queue.hpp>
#include <backends/cpu/loops/strides/strided_pointer_iterator.hpp>
#include <core/hardware/host_memory/host_buffer.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/lookup_layout_plan.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/indexing/take_along_axis_operation.hpp>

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

// Reads the element of a line at the position beside every result, without
// checking the position.
class element_reader
{
public:
	explicit element_reader(std::ptrdiff_t stride) noexcept
		: m_stride(stride)
	{
	}

	template <typename T, typename... Strides>
	void operator()(
		const std::tuple<T*, const T*, const std::int64_t*> &pointers,
		const std::tuple<Strides...> &strides,
		std::size_t count
	) const noexcept
	{
		const auto result = make_strided_pointer_iterator(
			std::get<0>(pointers),
			std::get<0>(strides)
		);
		const auto lines = make_strided_pointer_iterator(
			std::get<1>(pointers),
			std::get<1>(strides)
		);
		const auto positions = make_strided_pointer_iterator(
			std::get<2>(pointers),
			std::get<2>(strides)
		);
		for (std::ptrdiff_t i = 0; i < static_cast<std::ptrdiff_t>(count); ++i)
		{
			const T *line = &lines[i];
			result[i] =
				line[static_cast<std::ptrdiff_t>(positions[i]) * m_stride];
		}
	}

private:
	std::ptrdiff_t m_stride;
};

struct element_reader_factory
{
	template <typename... Outs, typename... Ins>
	element_reader operator()(
		const ops::take_along_axis_operation&,
		type_list<Outs...>,
		type_list<Ins...>,
		const lookup_layout_plan &plan
	) const
	{
		std::vector<std::ptrdiff_t> strides;
		plan.get_input_core(0).get_strides(strides);
		return element_reader(strides[0]);
	}
};

// The builder accepts single precision alone, so that the test instantiates
// the program for one element type.
template <typename... Types>
struct float32_only : std::is_same<std::tuple<Types...>, std::tuple<float>>
{
};

using reader_builder = lookup_program_builder<
	ops::take_along_axis_operation,
	element_reader_factory,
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

template <typename T>
std::shared_ptr<host_buffer> make_buffer(const std::vector<T> &values)
{
	const auto result =
		std::make_shared<host_buffer>(values.size() * sizeof(T), alignof(T));
	std::copy(
		values.begin(),
		values.end(),
		static_cast<T*>(result->get_host_ptr())
	);
	return result;
}

// Build the program reading lines along an axis and execute it.
std::vector<float> read_lines(
	std::size_t axis,
	const std::vector<std::size_t> &value_extents,
	const std::vector<float> &values,
	const std::vector<std::size_t> &position_extents,
	const std::vector<std::int64_t> &positions,
	thread_pool &pool
)
{
	const std::vector<operand_descriptor> outputs = {
		describe(position_extents, numerical_type::float32)
	};
	const std::vector<operand_descriptor> inputs = {
		describe(value_extents, numerical_type::float32),
		describe(position_extents, numerical_type::int64)
	};
	const reader_builder builder;
	cpu_command_queue queue(get_serial_pool());
	const auto program = builder.build(
		ops::take_along_axis_operation(ops::axis_list{ axis }),
		make_span(outputs),
		make_span(inputs),
		queue,
		nullptr
	);
	REQUIRE( program != nullptr );

	const auto result =
		make_buffer(std::vector<float>(positions.size(), 0.0F));
	const std::vector<std::shared_ptr<buffer>> output_operands { result };
	const std::vector<std::shared_ptr<const buffer>> input_operands {
		make_buffer(values),
		make_buffer(positions)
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
	return std::vector<float>(data, data + positions.size());
}

} // anonymous namespace

TEST_CASE(
	"lookup_program_builder should report its target operation id",
	"[lookup_program_builder]"
)
{
	const reader_builder builder;

	CHECK(
		builder.get_operation_id() ==
		operation_id::of<ops::take_along_axis_operation>()
	);
}

TEST_CASE(
	"lookup_program_builder should hand its kernel the core of the batch "
	"element of every element",
	"[lookup_program_builder]"
)
{
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	// Two lines of three values along the last axis.
	CHECK(
		read_lines(
			1,
			{ 2, 3 },
			{ 10, 11, 12, 20, 21, 22 },
			{ 2, 2 },
			{ 2, 0, 1, 1 },
			pool
		) == std::vector<float>{ 12, 10, 21, 21 }
	);
	// Two lines of three values along the first axis.
	CHECK(
		read_lines(
			0,
			{ 3, 2 },
			{ 10, 11, 20, 21, 30, 31 },
			{ 2, 2 },
			{ 2, 0, 0, 1 },
			pool
		) == std::vector<float>{ 30, 11, 10, 21 }
	);
}

TEST_CASE(
	"lookup_program_builder should broadcast the batch axes of the input it "
	"looks up",
	"[lookup_program_builder]"
)
{
	// One line of three values serves the two lines of positions.
	CHECK(
		read_lines(
			1,
			{ 3 },
			{ 10, 11, 12 },
			{ 2, 2 },
			{ 2, 0, 1, 1 },
			*get_serial_pool()
		) == std::vector<float>{ 12, 10, 11, 11 }
	);
}

TEST_CASE(
	"lookup_program_builder should decline the element types its support "
	"predicate rejects",
	"[lookup_program_builder]"
)
{
	const reader_builder builder;
	const ops::take_along_axis_operation operation(ops::axis_list{ 0 });
	cpu_command_queue queue(get_serial_pool());
	const std::vector<operand_descriptor> outputs = {
		describe({ 4 }, numerical_type::float64)
	};
	const std::vector<operand_descriptor> inputs = {
		describe({ 4 }, numerical_type::float64),
		describe({ 4 }, numerical_type::int64)
	};

	CHECK(
		builder.get_suitability(
			operation, make_span(outputs), make_span(inputs), queue
		) == backend_priority::unsupported
	);
}
