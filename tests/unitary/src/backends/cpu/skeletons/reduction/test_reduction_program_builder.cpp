// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/skeletons/reduction/reduction_program_builder.hpp>

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/reduction_element_adaptor.hpp>
#include <backends/cpu/skeletons/default_kernel_factory.hpp>
#include <backends/cpu/skeletons/reduction/reducer_reduction_kernel.hpp>
#include <rexlib/backends/cpu/hardware/cpu_command_queue.hpp>
#include <core/hardware/host_memory/host_buffer.hpp>

#include <rexlib/backends/cpu/hardware/cpu_program.hpp>
#include <rexlib/backends/cpu/hardware/thread_pool.hpp>
#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/buffer.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_cast.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/reduction/sum_operation.hpp>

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

// The builders accept single precision alone, so that the test instantiates
// the reduction for one element type.
template <typename... Types>
struct float32_only : std::is_same<std::tuple<Types...>, std::tuple<float>>
{
};

using sum_builder = reduction_program_builder<
	ops::sum_operation,
	default_kernel_factory<
		reduction_element_adaptor<reducer_reduction_kernel<portable::sum_reducer>>
	>,
	float32_only
>;

// Folds to the largest linear index of the elements it is handed.
class last_index_kernel
{
public:
	template <typename Outputs, typename Inputs>
	struct accumulators
	{
		using type = type_list<std::size_t>;
	};

	template <typename T>
	void seed(std::size_t &last, const T*, std::size_t index) const noexcept
	{
		last = index;
	}

	template <typename T>
	void combine(
		std::size_t &last,
		const T*,
		std::size_t index
	) const noexcept
	{
		last = std::max(last, index);
	}

	void merge(std::size_t &last, const std::size_t &other) const noexcept
	{
		last = std::max(last, other);
	}

	template <typename T>
	void finalize(
		T *result,
		const std::size_t &last,
		std::size_t
	) const noexcept
	{
		*result = numerical_cast<T>(static_cast<float>(last));
	}
};

using last_index_builder = reduction_program_builder<
	ops::sum_operation,
	default_kernel_factory<reduction_element_adaptor<last_index_kernel>>,
	float32_only,
	linear_index_tag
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
	"reduction_program_builder should report its target operation id",
	"[reduction_program_builder]"
)
{
	const sum_builder builder;

	CHECK(
		builder.get_operation_id() == operation_id::of<ops::sum_operation>()
	);
}

TEST_CASE(
	"reduction_program_builder should fold the inputs along the axes the "
	"operation names",
	"[reduction_program_builder]"
)
{
	// Two rows of three elements.
	const std::vector<float> values = { 1, 2, 3, 10, 20, 30 };
	thread_pool threads(3);
	auto &pool = GENERATE(0, 1) == 0 ? *get_serial_pool() : threads;

	SECTION( "along the rows" )
	{
		const auto result = run<sum_builder>(
			ops::sum_operation(ops::axis_list{ 1 }, false),
			{ 2 },
			{ 2, 3 },
			values,
			pool
		);

		CHECK( result == std::vector<float>{ 6, 60 } );
	}

	SECTION( "along the columns, keeping the axis" )
	{
		const auto result = run<sum_builder>(
			ops::sum_operation(ops::axis_list{ 0 }, true),
			{ 1, 3 },
			{ 2, 3 },
			values,
			pool
		);

		CHECK( result == std::vector<float>{ 11, 22, 33 } );
	}

	SECTION( "along every axis" )
	{
		const auto result = run<sum_builder>(
			ops::sum_operation(ops::axis_list{ 0, 1 }, false),
			{},
			{ 2, 3 },
			values,
			pool
		);

		CHECK( result == std::vector<float>{ 66 } );
	}
}

TEST_CASE(
	"reduction_program_builder should hand its kernel the index within the "
	"reduced space",
	"[reduction_program_builder]"
)
{
	const std::vector<float> values(12, 0.0F);

	// Three rows of four elements: the last index of a row is three.
	const auto result = run<last_index_builder>(
		ops::sum_operation(ops::axis_list{ 1 }, false),
		{ 3 },
		{ 3, 4 },
		values,
		*get_serial_pool()
	);

	CHECK( result == std::vector<float>{ 3, 3, 3 } );
}

TEST_CASE(
	"reduction_program_builder should decline the element types its support "
	"predicate rejects",
	"[reduction_program_builder]"
)
{
	const sum_builder builder;
	const ops::sum_operation operation(ops::axis_list{ 0 }, false);
	cpu_command_queue queue(get_serial_pool());
	const std::vector<std::size_t> extents = { 4 };
	const std::vector<std::size_t> scalar;
	const std::vector<operand_descriptor> outputs = {
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(scalar)),
			numerical_type::float64,
			nullptr
		)
	};
	const std::vector<operand_descriptor> inputs = {
		operand_descriptor(
			strided_layout::make_contiguous_layout(make_span(extents)),
			numerical_type::float64,
			nullptr
		)
	};

	CHECK(
		builder.get_suitability(
			operation, make_span(outputs), make_span(inputs), queue
		) == backend_priority::unsupported
	);
}
