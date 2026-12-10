// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/elementwise/elementwise_program_builder.hpp>

#include <hardware/device_memory_resource.hpp>
#include <loops/element_index_tags.hpp>
#include <loops/flat_layout.hpp>
#include <loops/kernel_layout.hpp>
#include <skeletons/elementwise/elementwise_launcher.hpp>
#include <skeletons/elementwise/elementwise_launcher_binder.hpp>
#include <skeletons/elementwise/elementwise_program.hpp>

#include "../../hardware/mock/mock_command_queue.hpp"

#include <rexlib/core/backend_priority.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/numerical/scalar_value.hpp>
#include <rexlib/core/operation/operation_id.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>
#include <rexlib/ops/creation/arange_operation.hpp>
#include <rexlib/ops/random/split_key_operation.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <tuple>
#include <typeinfo>
#include <vector>

using namespace rexlib;

namespace
{

/// A launcher that launches nothing.
void launch_nothing(
	cudaStream_t /*stream*/,
	const cuda::launch_geometry& /*geometry*/,
	const cuda::flat_layout<3>& /*layout*/,
	const std::array<void*, 1>& /*outputs*/,
	const std::array<const void*, 2>& /*inputs*/
)
{
}

/// The launchers of a program of one output and two inputs that has a
/// kernel for 32 bit integers and for single precision only.
struct test_launchers
{
	using indexing_type = cuda::no_index_tag;
	using table_type = cuda::elementwise_launch_table<1, 2>;

	static const table_type& get() noexcept
	{
		static const table_type table = []
		{
			table_type result = {};
			result[static_cast<std::size_t>(numerical_type::int32)] =
				&launch_nothing;
			result[static_cast<std::size_t>(numerical_type::float32)] =
				&launch_nothing;
			return result;
		}();

		return table;
	}
};

using test_builder =
	cuda::elementwise_program_builder<ops::add_operation, test_launchers>;

/// A launcher of a kernel that is handed an index, which launches nothing.
void launch_nothing_indexed(
	cudaStream_t /*stream*/,
	const cuda::launch_geometry& /*geometry*/,
	const cuda::flat_layout<3>& /*layout*/,
	const std::array<void*, 1>& /*outputs*/,
	const std::array<const void*, 1>& /*inputs*/
)
{
}

/// The launchers of a program of one output and one input whose kernel is
/// handed the index within the core of the output, for 64 bit unsigned
/// integers only.
struct test_indexed_launchers
{
	using indexing_type = cuda::core_index_tag;
	using table_type = cuda::elementwise_launch_table<1, 1, 1>;

	static const table_type& get() noexcept
	{
		static const table_type table = []
		{
			table_type result = {};
			result[static_cast<std::size_t>(numerical_type::uint64)] =
				&launch_nothing_indexed;
			return result;
		}();

		return table;
	}
};

using test_indexed_builder = cuda::elementwise_program_builder<
	ops::split_key_operation,
	test_indexed_launchers
>;

/// The first value and the step of an arange.
using test_arguments = std::tuple<scalar_value, scalar_value>;

std::vector<test_arguments>& get_bound_arguments()
{
	static std::vector<test_arguments> arguments;
	return arguments;
}

/// A binder that records its arguments and makes a launcher that launches
/// nothing.
cuda::bound_elementwise_launcher<1, 0, 1> bind_nothing(
	const test_arguments &arguments
)
{
	get_bound_arguments().push_back(arguments);
	return [] (
		cudaStream_t /*stream*/,
		const cuda::launch_geometry& /*geometry*/,
		const cuda::flat_layout<2>& /*layout*/,
		const std::array<void*, 1>& /*outputs*/,
		const std::array<const void*, 0>& /*inputs*/
	)
	{
	};
}

/// A binder that refuses its arguments.
cuda::bound_elementwise_launcher<1, 0, 1> bind_refusing(
	const test_arguments& /*arguments*/
)
{
	throw std::bad_cast();
}

/// The binders of a program of one output whose kernel takes arguments and
/// is handed an index: one for 32 bit integers, and one for single
/// precision that refuses every argument.
struct test_binders
{
	using indexing_type = cuda::core_index_tag;
	using table_type = cuda::elementwise_binder_table<test_arguments, 1, 0, 1>;

	static const table_type& get() noexcept
	{
		static const table_type table = []
		{
			table_type result = {};
			result[static_cast<std::size_t>(numerical_type::int32)] =
				&bind_nothing;
			result[static_cast<std::size_t>(numerical_type::float32)] =
				&bind_refusing;
			return result;
		}();

		return table;
	}
};

/// Reads the first value and the step of an arange.
struct test_functor_arguments
{
	test_arguments operator()(const ops::arange_operation &operation) const
	{
		return std::make_tuple(operation.get_start(), operation.get_step());
	}
};

using test_binding_builder = cuda::elementwise_program_builder<
	ops::arange_operation,
	test_binders,
	test_functor_arguments
>;

operand_descriptor make_operand(
	const std::vector<std::size_t> &extents,
	numerical_type type,
	const memory_resource &resource
)
{
	return operand_descriptor(
		strided_layout::make_contiguous_layout(make_span(extents)),
		type,
		&resource
	);
}

} // anonymous namespace

TEST_CASE(
	"an elementwise_program_builder should build the programs of its "
	"operation",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;

	CHECK(
		builder.get_operation_id() == operation_id::of<ops::add_operation>()
	);
}

TEST_CASE(
	"an elementwise_program_builder should merge the axes of operands "
	"that lie alike",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;
	const cuda::device_memory_resource memory(0);
	const auto operand = make_operand({ 3, 5 }, numerical_type::int32, memory);
	const std::array<operand_descriptor, 1> outputs = { operand };
	const std::array<operand_descriptor, 2> inputs = { operand, operand };

	const auto layout = builder.make_plan(
		ops::add_operation(),
		make_span(outputs),
		make_span(inputs)
	);

	CHECK( layout.get_number_of_operands() == 3 );
	CHECK( layout.get_element_count() == 15 );
	CHECK( layout.get_kernel_rank() == 1 );
	CHECK( layout.get_launch_count() == 1 );
	CHECK( layout.is_dense(0, 4) );
	CHECK( layout.is_dense(2, 4) );
}

TEST_CASE(
	"an elementwise_program_builder should broadcast an input in the "
	"frame of the outputs",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;
	const cuda::device_memory_resource memory(0);
	const std::array<operand_descriptor, 1> outputs = {
		make_operand({ 3, 5 }, numerical_type::float32, memory)
	};
	const std::array<operand_descriptor, 2> inputs = {
		make_operand({ 3, 5 }, numerical_type::float32, memory),
		make_operand({ 5 }, numerical_type::float32, memory),
	};

	const auto layout = builder.make_plan(
		ops::add_operation(),
		make_span(outputs),
		make_span(inputs)
	);
	const auto flat = layout.make_flat_layout<3>(0);

	// The inner axis walks the five elements of every operand, and the
	// outer one leaves the broadcast input where it is.
	REQUIRE( flat.get_rank() == 2 );
	CHECK( flat.get_extent(0) == 5 );
	CHECK( flat.get_extent(1) == 3 );
	CHECK( flat.get_stride(0, 0) == 4 );
	CHECK( flat.get_stride(2, 0) == 4 );
	CHECK( flat.get_stride(0, 1) == 20 );
	CHECK( flat.get_stride(1, 1) == 20 );
	CHECK( flat.get_stride(2, 1) == 0 );
}

TEST_CASE(
	"an elementwise_program_builder should take the sizes of the elements "
	"of each operand",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;
	const cuda::device_memory_resource memory(0);
	const auto operand =
		make_operand({ 6 }, numerical_type::complex_float64, memory);
	const std::array<operand_descriptor, 1> outputs = { operand };
	const std::array<operand_descriptor, 2> inputs = { operand, operand };

	const auto layout = builder.make_plan(
		ops::add_operation(),
		make_span(outputs),
		make_span(inputs)
	);

	CHECK( layout.make_flat_layout<3>(0).get_stride(1, 0) == 16 );
}

TEST_CASE(
	"an elementwise_program_builder should build an elementwise program "
	"for the types its launchers have",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;
	const ops::add_operation operation;
	const cuda::device_memory_resource memory(0);
	cuda::mock_command_queue queue;
	const auto operand = make_operand({ 3, 5 }, numerical_type::int32, memory);
	const std::array<operand_descriptor, 1> outputs = { operand };
	const std::array<operand_descriptor, 2> inputs = { operand, operand };

	const auto result = builder.build(
		operation,
		make_span(outputs),
		make_span(inputs),
		queue,
		nullptr
	);

	REQUIRE( result != nullptr );
	CHECK(
		dynamic_cast<const cuda::elementwise_program<1, 2>*>(result.get()) !=
		nullptr
	);
}

TEST_CASE(
	"an elementwise_program_builder should refuse to build for a type its "
	"launchers lack",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;
	const ops::add_operation operation;
	const cuda::device_memory_resource memory(0);
	cuda::mock_command_queue queue;
	const auto operand = make_operand({ 3, 5 }, numerical_type::int8, memory);
	const std::array<operand_descriptor, 1> outputs = { operand };
	const std::array<operand_descriptor, 2> inputs = { operand, operand };

	CHECK_THROWS_AS(
		builder.build(
			operation,
			make_span(outputs),
			make_span(inputs),
			queue,
			nullptr
		),
		std::logic_error
	);
}

TEST_CASE(
	"an elementwise_program_builder should not be suitable for another "
	"backend's queue",
	"[elementwise_program_builder]"
)
{
	const test_builder builder;
	const ops::add_operation operation;
	const cuda::device_memory_resource memory(0);
	cuda::mock_command_queue queue;
	const auto operand = make_operand({ 3, 5 }, numerical_type::int32, memory);
	const std::array<operand_descriptor, 1> outputs = { operand };
	const std::array<operand_descriptor, 2> inputs = { operand, operand };

	CHECK(
		builder.get_suitability(
			operation,
			make_span(outputs),
			make_span(inputs),
			queue
		) ==
		backend_priority::unsupported
	);
}

TEST_CASE(
	"an elementwise_program_builder should add the index within the core "
	"of the outputs for launchers that are handed it",
	"[elementwise_program_builder]"
)
{
	const test_indexed_builder builder;
	const cuda::device_memory_resource memory(0);
	const std::array<operand_descriptor, 1> outputs = {
		make_operand({ 2, 3 }, numerical_type::uint64, memory)
	};
	const std::array<operand_descriptor, 1> inputs = {
		make_operand({ 2 }, numerical_type::uint64, memory)
	};

	const auto layout = builder.make_plan(
		ops::split_key_operation(3),
		make_span(outputs),
		make_span(inputs)
	);
	REQUIRE( layout.get_number_of_operands() == 3 );
	const auto flat = layout.make_flat_layout<3>(0);

	// The inner axis walks the keys split from one, along which the index
	// counts, and the outer one the keys that are split.
	REQUIRE( flat.get_rank() == 2 );
	CHECK( flat.get_extent(0) == 3 );
	CHECK( flat.get_extent(1) == 2 );
	CHECK( flat.get_stride(0, 0) == 8 );
	CHECK( flat.get_stride(1, 0) == 0 );
	CHECK( flat.get_stride(2, 0) == 1 );
	CHECK( flat.get_stride(0, 1) == 24 );
	CHECK( flat.get_stride(1, 1) == 8 );
	CHECK( flat.get_stride(2, 1) == 0 );
	CHECK( flat.get_offset(2) == 0 );
}

TEST_CASE(
	"an elementwise_program_builder should build a program that hands "
	"its kernel the indices of its launchers",
	"[elementwise_program_builder]"
)
{
	const test_indexed_builder builder;
	const ops::split_key_operation operation(3);
	const cuda::device_memory_resource memory(0);
	cuda::mock_command_queue queue;
	const std::array<operand_descriptor, 1> outputs = {
		make_operand({ 2, 3 }, numerical_type::uint64, memory)
	};
	const std::array<operand_descriptor, 1> inputs = {
		make_operand({ 2 }, numerical_type::uint64, memory)
	};

	const auto result = builder.build(
		operation,
		make_span(outputs),
		make_span(inputs),
		queue,
		nullptr
	);

	REQUIRE( result != nullptr );
	CHECK(
		dynamic_cast<const cuda::elementwise_program<1, 1, 1>*>(
			result.get()
		) !=
		nullptr
	);
}

TEST_CASE(
	"an elementwise_program_builder should hand a binder the arguments "
	"read from the operation",
	"[elementwise_program_builder]"
)
{
	const test_binding_builder builder;
	const ops::arange_operation operation(
		scalar_value(std::int32_t(7)),
		scalar_value(std::int32_t(-2)),
		5
	);
	const cuda::device_memory_resource memory(0);
	cuda::mock_command_queue queue;
	const std::array<operand_descriptor, 1> outputs = {
		make_operand({ 5 }, numerical_type::int32, memory)
	};
	get_bound_arguments().clear();

	const auto result = builder.build(
		operation,
		make_span(outputs),
		span<const operand_descriptor>(),
		queue,
		nullptr
	);

	REQUIRE( result != nullptr );
	CHECK(
		dynamic_cast<const cuda::elementwise_program<1, 0, 1>*>(
			result.get()
		) !=
		nullptr
	);
	REQUIRE( get_bound_arguments().size() == 1 );
	const auto &arguments = get_bound_arguments().front();
	CHECK( scalar_value_cast<std::int32_t>(std::get<0>(arguments)) == 7 );
	CHECK( scalar_value_cast<std::int32_t>(std::get<1>(arguments)) == -2 );
}

TEST_CASE(
	"an elementwise_program_builder should build no program when a binder "
	"refuses the arguments of the operation",
	"[elementwise_program_builder]"
)
{
	const test_binding_builder builder;
	const ops::arange_operation operation(
		scalar_value(1.0F),
		scalar_value(0.5F),
		5
	);
	const cuda::device_memory_resource memory(0);
	cuda::mock_command_queue queue;
	const std::array<operand_descriptor, 1> outputs = {
		make_operand({ 5 }, numerical_type::float32, memory)
	};

	CHECK_THROWS_AS(
		builder.build(
			operation,
			make_span(outputs),
			span<const operand_descriptor>(),
			queue,
			nullptr
		),
		std::bad_cast
	);
}
