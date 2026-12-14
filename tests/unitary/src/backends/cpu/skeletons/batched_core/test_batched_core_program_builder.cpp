// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/batched_core/batched_core_operand_cores.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_program_builder.hpp>

#include <backends/cpu/hardware/cpu_command_queue.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <core/hardware/host_memory/host_buffer.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/linalg/matmul_operation.hpp>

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

// Multiplies two matrices the plain way, reading every core it is handed
// through the plan.
class plain_product_kernel
{
public:
	template <typename T>
	void operator()(
		const batched_core_layout_plan &plan,
		const loop_schedule&,
		T *out,
		const T *left,
		const T *right
	) const noexcept
	{
		const auto out_core = get_output_core(plan, 0);
		const auto left_core = get_input_core(plan, 0);
		const auto right_core = get_input_core(plan, 1);
		const auto rows = static_cast<std::ptrdiff_t>(left_core.get_extent(0));
		const auto inner = static_cast<std::ptrdiff_t>(left_core.get_extent(1));
		const auto columns =
			static_cast<std::ptrdiff_t>(right_core.get_extent(1));

		for (std::ptrdiff_t i = 0; i < rows; ++i)
		{
			for (std::ptrdiff_t j = 0; j < columns; ++j)
			{
				T sum = T();
				for (std::ptrdiff_t k = 0; k < inner; ++k)
				{
					sum = static_cast<T>(
						sum +
						left[
							i * left_core.get_stride(0) +
							k * left_core.get_stride(1)
						] *
						right[
							k * right_core.get_stride(0) +
							j * right_core.get_stride(1)
						]
					);
				}
				out[
					i * out_core.get_stride(0) + j * out_core.get_stride(1)
				] = sum;
			}
		}
	}

	std::size_t get_element_cost() const noexcept
	{
		return 8;
	}

	std::size_t get_inner_count() const noexcept
	{
		return 0;
	}
};

struct plain_product_factory
{
	template <typename... Outs, typename... Ins>
	plain_product_kernel operator()(
		const ops::matmul_operation&,
		type_list<Outs...>,
		type_list<Ins...>,
		const batched_core_layout_plan&
	) const
	{
		return plain_product_kernel();
	}
};

template <typename... Types>
struct float32_only : std::is_same<std::tuple<Types...>, std::tuple<float>>
{
};

using product_builder = batched_core_program_builder<
	ops::matmul_operation,
	plain_product_factory,
	float32_only
>;

operand_descriptor make_operand_descriptor(
	std::vector<std::size_t> extents,
	numerical_type type = numerical_type::float32
)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		type,
		nullptr
	);
}

std::shared_ptr<host_buffer> fill(const std::vector<float> &values)
{
	auto result = std::make_shared<host_buffer>(
		values.size() * sizeof(float),
		alignof(float)
	);
	std::copy(
		values.begin(),
		values.end(),
		static_cast<float*>(result->get_host_ptr())
	);
	return result;
}

} // anonymous namespace

TEST_CASE(
	"batched_core_program_builder should report its target operation id",
	"[batched_core_program_builder]"
)
{
	const product_builder builder;

	CHECK(
		builder.get_operation_id() ==
		operation_id::of<ops::matmul_operation>()
	);
}

TEST_CASE(
	"batched_core_program_builder should run the kernel once per batch "
	"element, on the operands placed there",
	"[batched_core_program_builder]"
)
{
	// Three 2 by 2 matrices, each multiplied by the same one.
	const std::vector<float> left = {
		1, 2, 3, 4,
		0, 1, 1, 0,
		2, 0, 0, 2
	};
	const std::vector<float> right = { 1, 1, 0, 1 };
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	const product_builder builder;
	const ops::matmul_operation operation;
	cpu_command_queue queue(get_serial_pool());
	const std::vector<operand_descriptor> outputs {
		make_operand_descriptor({ 3, 2, 2 })
	};
	const std::vector<operand_descriptor> inputs {
		make_operand_descriptor({ 3, 2, 2 }),
		make_operand_descriptor({ 2, 2 })
	};
	const auto program = builder.build(
		operation,
		make_span(outputs),
		make_span(inputs),
		queue,
		nullptr
	);
	REQUIRE( program != nullptr );

	const auto result = fill(std::vector<float>(12, -1.0F));
	const std::vector<std::shared_ptr<buffer>> output_operands { result };
	const std::vector<std::shared_ptr<const buffer>> input_operands {
		fill(left),
		fill(right)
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
	const std::vector<float> expected = {
		1, 3, 3, 7,
		0, 1, 1, 1,
		2, 2, 0, 2
	};
	CHECK( std::vector<float>(data, data + 12) == expected );
}

TEST_CASE(
	"batched_core_program_builder should decline an operand without the "
	"axes of its core",
	"[batched_core_program_builder]"
)
{
	const product_builder builder;
	const ops::matmul_operation operation;
	cpu_command_queue queue(get_serial_pool());
	const std::vector<operand_descriptor> outputs {
		make_operand_descriptor({ 2, 2 })
	};
	const std::vector<operand_descriptor> inputs {
		make_operand_descriptor({ 2, 2 }),
		make_operand_descriptor({ 2 })
	};

	CHECK(
		builder.get_suitability(
			operation, make_span(outputs), make_span(inputs), queue
		) == backend_priority::unsupported
	);
}

TEST_CASE(
	"batched_core_program_builder should decline the element types its "
	"support predicate rejects",
	"[batched_core_program_builder]"
)
{
	const product_builder builder;
	const ops::matmul_operation operation;
	cpu_command_queue queue(get_serial_pool());
	const std::vector<operand_descriptor> outputs {
		make_operand_descriptor({ 2, 2 }, numerical_type::float64)
	};
	const std::vector<operand_descriptor> inputs {
		make_operand_descriptor({ 2, 2 }, numerical_type::float64),
		make_operand_descriptor({ 2, 2 }, numerical_type::float64)
	};

	CHECK(
		builder.get_suitability(
			operation, make_span(outputs), make_span(inputs), queue
		) == backend_priority::unsupported
	);
}
