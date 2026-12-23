// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/reduce_map/reduce_map_program_builder.hpp>

#include <rexlib/backends/cpu/hardware/cpu_command_queue.hpp>
#include <backends/cpu/loops/elementwise_element_adaptor.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>
#include <core/hardware/host_memory/host_buffer.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/power/softmax_operation.hpp>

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

// The statistics of a block: its total, in single precision.
template <typename... Ins>
struct float_statistics
{
	using type = float;
};

// Divides an element by the total of its block.
class block_share
{
public:
	void operator()(
		float *share,
		const float *value,
		const float *total
	) const noexcept
	{
		*share = *value / *total;
	}
};

// Builds, for the softmax operation, a program that divides every element
// by the total along the axes the operation names.
using share_builder = reduce_map_program_builder<
	ops::softmax_operation,
	float_statistics,
	default_kernel_factory<
		reduction_element_adaptor<reducer_reduction_kernel<portable::sum_reducer>>
	>,
	default_kernel_factory<elementwise_element_adaptor<block_share>>,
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

std::shared_ptr<cpu_program> build(
	const ops::softmax_operation &operation,
	const std::vector<std::size_t> &extents
)
{
	const std::vector<operand_descriptor> operands = { describe(extents) };
	const share_builder builder;
	cpu_command_queue queue(get_serial_pool());
	const auto program = builder.build(
		operation,
		make_span(operands),
		make_span(operands),
		queue,
		nullptr
	);
	REQUIRE( program != nullptr );
	return std::dynamic_pointer_cast<cpu_program>(program);
}

std::vector<float> compute_shares(
	const cpu_program &program,
	const std::vector<float> &values,
	thread_pool &pool
)
{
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

	std::vector<std::shared_ptr<buffer>> scratch_operands;
	for (const auto &requirement : program.get_scratch_requirements())
	{
		scratch_operands.push_back(
			std::make_shared<host_buffer>(
				requirement.get_size(),
				requirement.get_alignment()
			)
		);
	}

	const std::vector<std::shared_ptr<buffer>> output_operands { result };
	const std::vector<std::shared_ptr<const buffer>> input_operands {
		input
	};
	const std::vector<content_stamp> input_stamps(input_operands.size());
	program.execute(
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
	"reduce_map_program_builder should report its target operation id",
	"[reduce_map_program_builder]"
)
{
	const share_builder builder;

	CHECK(
		builder.get_operation_id() ==
		operation_id::of<ops::softmax_operation>()
	);
}

TEST_CASE(
	"reduce_map_program_builder should require scratch for the statistics "
	"of every block",
	"[reduce_map_program_builder]"
)
{
	const auto program =
		build(ops::softmax_operation(ops::axis_list{ 1 }), { 5, 3 });

	const auto requirements = program->get_scratch_requirements();

	REQUIRE( requirements.size() == 1 );
	CHECK( requirements[0].get_size() == 5 * sizeof(float) );
	CHECK( requirements[0].get_alignment() == alignof(float) );
	CHECK( requirements[0].get_affinity() == memory_resource_affinity::host );
}

TEST_CASE(
	"reduce_map_program_builder should reduce and map along the axes the "
	"operation names",
	"[reduce_map_program_builder]"
)
{
	// Two rows of three elements.
	const std::vector<float> values = { 1, 1, 2, 2, 6, 8 };
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	SECTION( "along the rows" )
	{
		const auto program =
			build(ops::softmax_operation(ops::axis_list{ 1 }), { 2, 3 });

		CHECK(
			compute_shares(*program, values, pool) ==
			std::vector<float>{ 0.25F, 0.25F, 0.5F, 0.125F, 0.375F, 0.5F }
		);
	}

	SECTION( "along the columns" )
	{
		const auto program =
			build(ops::softmax_operation(ops::axis_list{ 0 }), { 2, 3 });

		const auto result = compute_shares(*program, values, pool);

		CHECK( result[0] == 1.0F / 3.0F );
		CHECK( result[2] == 0.2F );
		CHECK( result[4] == 6.0F / 7.0F );
	}

	SECTION( "along every axis" )
	{
		const auto program =
			build(ops::softmax_operation(ops::axis_list{ 0, 1 }), { 2, 3 });

		CHECK(
			compute_shares(*program, values, pool) ==
			std::vector<float>{ 0.05F, 0.05F, 0.1F, 0.1F, 0.3F, 0.4F }
		);
	}
}

TEST_CASE(
	"reduce_map_program_builder should decline the element types its "
	"support predicate rejects",
	"[reduce_map_program_builder]"
)
{
	const share_builder builder;
	const ops::softmax_operation operation(ops::axis_list{ 0 });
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
