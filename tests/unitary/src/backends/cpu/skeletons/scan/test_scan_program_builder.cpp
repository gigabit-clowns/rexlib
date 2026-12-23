// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/scan/scan_program_builder.hpp>

#include <rexlib/backends/cpu/hardware/cpu_command_queue.hpp>
#include <core/hardware/host_memory/host_buffer.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/reduction/cumulative_sum_operation.hpp>

#include "../../hardware/mock/serial_pool.hpp"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <tuple>
#include <type_traits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

// The builder accepts single precision alone, so that the test instantiates
// the program for one element type.
template <typename... Types>
struct float32_only : std::is_same<std::tuple<Types...>, std::tuple<float>>
{
};

using sum_scan_builder = scan_program_builder<
	ops::cumulative_sum_operation,
	portable::sum_reducer,
	float32_only
>;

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

// Build the program of a scan along an axis and execute it on the values.
std::vector<float> accumulate(
	std::size_t axis,
	const std::vector<std::size_t> &extents,
	const std::vector<float> &values,
	thread_pool &pool
)
{
	const std::vector<operand_descriptor> operands = { describe(extents) };
	const sum_scan_builder builder;
	cpu_command_queue queue(get_serial_pool());
	const auto program = builder.build(
		ops::cumulative_sum_operation(ops::axis_list{ axis }),
		make_span(operands),
		make_span(operands),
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
	const auto result = std::make_shared<host_buffer>(
		values.size() * sizeof(float),
		alignof(float)
	);
	const std::vector<std::shared_ptr<buffer>> output_operands { result };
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

	const auto *data = static_cast<const float*>(result->get_host_ptr());
	return std::vector<float>(data, data + values.size());
}

} // anonymous namespace

TEST_CASE(
	"scan_program_builder should report its target operation id",
	"[scan_program_builder]"
)
{
	const sum_scan_builder builder;

	CHECK(
		builder.get_operation_id() ==
		operation_id::of<ops::cumulative_sum_operation>()
	);
}

TEST_CASE(
	"scan_program_builder should scan along the axis the operation names",
	"[scan_program_builder]"
)
{
	// Two rows of three elements.
	const std::vector<float> values = { 1, 2, 4, 8, 16, 32 };
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	CHECK(
		accumulate(1, { 2, 3 }, values, pool) ==
		std::vector<float>{ 1, 3, 7, 8, 24, 56 }
	);
	CHECK(
		accumulate(0, { 2, 3 }, values, pool) ==
		std::vector<float>{ 1, 2, 4, 9, 18, 36 }
	);
}

TEST_CASE(
	"scan_program_builder should scan slabs along an axis that is not the "
	"most local one",
	"[scan_program_builder]"
)
{
	// Three rows of 256 elements: more than the smallest slab.
	std::vector<float> values(3 * 256);
	for (std::size_t i = 0; i < values.size(); ++i)
	{
		values[i] = static_cast<float>(i % 256);
	}

	const auto result =
		accumulate(0, { 3, 256 }, values, *get_serial_pool());

	for (std::size_t i = 0; i < values.size(); ++i)
	{
		const auto row = static_cast<float>(i / 256 + 1);
		REQUIRE( result[i] == row * static_cast<float>(i % 256) );
	}
}

TEST_CASE(
	"scan_program_builder should decline the element types its support "
	"predicate rejects",
	"[scan_program_builder]"
)
{
	const sum_scan_builder builder;
	const ops::cumulative_sum_operation operation(ops::axis_list{ 0 });
	cpu_command_queue queue(get_serial_pool());
	const std::vector<operand_descriptor> operands = {
		describe({ 4 }, numerical_type::float64)
	};

	CHECK(
		builder.get_suitability(
			operation, make_span(operands), make_span(operands), queue
		) == backend_priority::unsupported
	);
}
