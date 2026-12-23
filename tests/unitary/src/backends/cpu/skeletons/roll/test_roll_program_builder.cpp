// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/roll/roll_program_builder.hpp>

#include <rexlib/backends/cpu/hardware/cpu_command_queue.hpp>
#include <core/hardware/host_memory/host_buffer.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/fourier/fftshift_operation.hpp>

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

// Shifts every axis forward by one element.
struct single_shift_policy
{
	static std::size_t shift_amount(std::size_t) noexcept
	{
		return 1;
	}
};

// The builder accepts single precision alone, so that the test instantiates
// the roll for one element type.
template <typename... Types>
struct float32_only : std::is_same<std::tuple<Types...>, std::tuple<float>>
{
};

using roll_builder = roll_program_builder<
	ops::fftshift_operation,
	single_shift_policy,
	float32_only
>;

template <typename Builder, typename Operation, typename T>
std::vector<T> run(
	const Operation &operation,
	const std::vector<std::size_t> &output_extents,
	const std::vector<std::size_t> &input_extents,
	const std::vector<T> &values,
	thread_pool &pool
)
{
	const auto describe = [] (const std::vector<std::size_t> &extents)
	{
		return operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type::float32,
			nullptr
		);
	};
	const std::vector<operand_descriptor> outputs = {
		describe(output_extents)
	};
	const std::vector<operand_descriptor> inputs = {
		describe(input_extents)
	};
	std::size_t output_count = 1;
	for (const auto extent : output_extents)
	{
		output_count *= extent;
	}

	const Builder builder;
	cpu_command_queue queue(get_serial_pool());
	const auto program = builder.build(
		operation,
		make_span(outputs),
		make_span(inputs),
		queue,
		nullptr
	);
	REQUIRE( program != nullptr );

	const auto input = std::make_shared<host_buffer>(
		values.size() * sizeof(T),
		alignof(T)
	);
	std::copy(
		values.begin(),
		values.end(),
		static_cast<T*>(input->get_host_ptr())
	);
	const auto result = std::make_shared<host_buffer>(
		output_count * sizeof(T),
		alignof(T)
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

	const auto *data = static_cast<const T*>(result->get_host_ptr());
	return std::vector<T>(data, data + output_count);
}

} // anonymous namespace

TEST_CASE(
	"roll_program_builder should report its target operation id",
	"[roll_program_builder]"
)
{
	const roll_builder builder;

	CHECK(
		builder.get_operation_id() ==
		operation_id::of<ops::fftshift_operation>()
	);
}

TEST_CASE(
	"roll_program_builder should roll the axes the operation names by the "
	"shift of its policy",
	"[roll_program_builder]"
)
{
	// Two rows of three elements.
	const std::vector<float> values = { 1, 2, 3, 4, 5, 6 };
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	SECTION( "along the rows" )
	{
		const auto result = run<roll_builder>(
			ops::fftshift_operation(ops::axis_list{ 1 }),
			{ 2, 3 },
			{ 2, 3 },
			values,
			pool
		);

		CHECK( result == std::vector<float>{ 3, 1, 2, 6, 4, 5 } );
	}

	SECTION( "along the columns" )
	{
		const auto result = run<roll_builder>(
			ops::fftshift_operation(ops::axis_list{ 0 }),
			{ 2, 3 },
			{ 2, 3 },
			values,
			pool
		);

		CHECK( result == std::vector<float>{ 4, 5, 6, 1, 2, 3 } );
	}

	SECTION( "along both axes" )
	{
		const auto result = run<roll_builder>(
			ops::fftshift_operation(ops::axis_list{ 0, 1 }),
			{ 2, 3 },
			{ 2, 3 },
			values,
			pool
		);

		CHECK( result == std::vector<float>{ 6, 4, 5, 3, 1, 2 } );
	}
}
