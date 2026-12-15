// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/core_map/core_map_program_builder.hpp>

#include <dispatch/find_device_table.hpp>
#include <hardware/cuda_command_queue.hpp>
#include <hardware/device_memory_resource.hpp>
#include <hardware/device_table.hpp>
#include <hardware/pooled_event_recorder.hpp>
#include <loops/core_map_schedule.hpp>
#include <loops/flat_layout.hpp>
#include <skeletons/core_map/core_map_build_context.hpp>
#include <skeletons/core_map/core_map_launcher.hpp>
#include <skeletons/core_map/core_map_plan.hpp>
#include <skeletons/core_map/core_map_program.hpp>

#include "../../hardware/mock/mock_command_queue.hpp"
#include "../../hardware/test_driver.hpp"

#include <rexlib/core/backend_priority.hpp>
#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/dispatch/typed_program_cache_key.hpp>
#include <rexlib/core/hardware/program.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/operation/operation_id.hpp>
#include <rexlib/core/span.hpp>
#include <rexlib/em/ops/optics/ctf_2d_operation.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>

#include <array>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <tuple>
#include <vector>

using namespace rexlib;

namespace
{

using test_arguments = std::tuple<std::size_t>;

/// The arguments the last binder was handed.
std::size_t bound_extent = 0;

/// A binder that keeps its arguments and makes a launcher that launches
/// nothing.
cuda::bound_core_map_launcher<1, 1> bind_nothing(
	const test_arguments &arguments
)
{
	bound_extent = std::get<0>(arguments);
	return [] (
		cudaStream_t /*stream*/,
		const cuda::launch_geometry& /*geometry*/,
		const cuda::flat_layout<2>& /*layout*/,
		const cuda::core_walk& /*walk*/,
		const cuda::core_map_schedule& /*schedule*/,
		const std::array<void*, 1>& /*outputs*/,
		const std::array<const void*, 1>& /*inputs*/,
		const std::array<cuda::device_core, 1>& /*output_cores*/,
		const std::array<cuda::device_core, 1>& /*input_cores*/
	)
	{
	};
}

/// The binders of ctf_2d, for single precision only.
struct test_launchers
{
	using table_type = cuda::core_map_binder_table<test_arguments, 1, 1>;

	static const table_type& get() noexcept
	{
		static const table_type table = []
		{
			table_type result = {};
			result[static_cast<std::size_t>(numerical_type::float32)] =
				&bind_nothing;
			return result;
		}();

		return table;
	}
};

/// Hands the binders the extent of the images.
struct test_arguments_reader
{
	test_arguments operator()(
		const em::ctf_2d_operation &operation,
		cuda::core_map_build_context& /*context*/
	) const
	{
		return test_arguments(operation.get_parameters().get_extent());
	}
};

using test_builder = cuda::core_map_program_builder<
	em::ctf_2d_operation,
	test_launchers,
	test_arguments_reader
>;

/// The CTF of 5 images of 6 x 6 pixels: a half spectrum of 6 x 4.
struct ctf_of_five_images
{
	explicit ctf_of_five_images(
		strided_layout result_layout =
			strided_layout::make_contiguous_layout(
				make_span(std::vector<std::size_t>{ 5, 6, 4 })
			),
		numerical_type type = numerical_type::float32,
		std::size_t extent = 6
	)
		: memory(0)
		, operation(extent, em::ctf_optics(300, 2.7, 0.1), 1.5)
		, outputs({{ operand_descriptor(result_layout, type, &memory) }})
		, inputs({{
			operand_descriptor(
				strided_layout::make_contiguous_layout(
					make_span(std::vector<std::size_t>{ 5, 4 })
				),
				type,
				&memory
			)
		}})
	{
	}

	cuda::device_memory_resource memory;
	em::ctf_2d_operation operation;
	std::array<operand_descriptor, 1> outputs;
	std::array<operand_descriptor, 1> inputs;
};

} // anonymous namespace

TEST_CASE(
	"a core_map_program_builder should build the programs of its operation",
	"[core_map_program_builder]"
)
{
	const test_builder builder;

	CHECK(
		builder.get_operation_id() ==
			operation_id::of<em::ctf_2d_operation>()
	);
}

TEST_CASE(
	"a core_map_program_builder should walk the core in the order of the "
	"memory of the outputs and share it out by tiles",
	"[core_map_program_builder]"
)
{
	const test_builder builder;
	const ctf_of_five_images ctf;

	const auto plan = builder.make_plan(
		ctf.operation,
		make_span(ctf.outputs),
		make_span(ctf.inputs)
	);

	const auto &walk = plan.get_walk();
	REQUIRE( walk.get_rank() == 2 );
	CHECK( walk.get_axis(0) == 1 );
	CHECK( walk.get_extent(0) == 4 );
	CHECK( walk.get_axis(1) == 0 );
	CHECK( walk.get_extent(1) == 6 );

	const auto &schedule = plan.get_schedule();
	CHECK( schedule.regime == cuda::core_map_regime::tiles );
	CHECK( schedule.span.get_divisor() == 24 );

	const auto &cores = plan.get_batched_core_plan();
	CHECK( cores.get_layout().get_element_count() == 5 );
	CHECK( cores.get_output_core(0).get_stride(0) == 16 );
	CHECK( cores.get_output_core(0).get_stride(1) == 4 );
	CHECK( cores.get_input_core(0).get_extent(0) == 4 );
	CHECK( cores.get_input_core(0).get_stride(0) == 4 );
}

TEST_CASE(
	"a core_map_program_builder should give each batch element a thread "
	"when the batch lies closer in memory than the core",
	"[core_map_program_builder]"
)
{
	const test_builder builder;
	// The images innermost: strides (1, 20, 5) in elements.
	const std::array<std::size_t, 3> order = {{ 2, 0, 1 }};
	const ctf_of_five_images ctf(
		strided_layout::make_contiguous_layout(
			make_span(std::vector<std::size_t>{ 6, 4, 5 })
		).permute(make_span(order))
	);

	const auto plan = builder.make_plan(
		ctf.operation,
		make_span(ctf.outputs),
		make_span(ctf.inputs)
	);

	CHECK( plan.get_schedule().regime == cuda::core_map_regime::batch_inner );
	const auto &walk = plan.get_walk();
	REQUIRE( walk.get_rank() == 2 );
	CHECK( walk.get_axis(0) == 1 );
	CHECK( walk.get_axis(1) == 0 );
}

TEST_CASE(
	"a core_map_program_builder should not support a core of 2^32 positions "
	"or more",
	"[core_map_program_builder]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const test_builder builder;
	cuda::cuda_command_queue queue(
		0,
		std::make_shared<cuda::pooled_event_recorder>(0),
		cuda::make_test_device_profile()
	);
	const auto suitability = [&](const ctf_of_five_images &ctf)
	{
		return builder.get_suitability(
			ctf.operation,
			make_span(ctf.outputs),
			make_span(ctf.inputs),
			queue
		);
	};

	CHECK( suitability(ctf_of_five_images()) == backend_priority::normal );
	// Images of 92682 pixels: 92682 x 46342 frequencies, above 2^32.
	CHECK(
		suitability(
			ctf_of_five_images(
				strided_layout::make_contiguous_layout(
					make_span(std::vector<std::size_t>{ 5, 92682, 46342 })
				),
				numerical_type::float32,
				92682
			)
		) == backend_priority::unsupported
	);
}

TEST_CASE(
	"a core_map_program_builder should build a core map program from the "
	"arguments of the operation",
	"[core_map_program_builder]"
)
{
	const test_builder builder;
	const ctf_of_five_images ctf;
	cuda::mock_command_queue queue;
	bound_extent = 0;

	const auto result = builder.build(
		ctf.operation,
		make_span(ctf.outputs),
		make_span(ctf.inputs),
		queue,
		nullptr
	);

	REQUIRE( result != nullptr );
	CHECK(
		dynamic_cast<const cuda::core_map_program<1, 1>*>(result.get()) !=
		nullptr
	);
	CHECK( bound_extent == 6 );
}

TEST_CASE(
	"a core_map_program_builder should refuse element types it has no "
	"launcher for",
	"[core_map_program_builder]"
)
{
	const test_builder builder;
	const ctf_of_five_images ctf(
		strided_layout::make_contiguous_layout(
			make_span(std::vector<std::size_t>{ 5, 6, 4 })
		),
		numerical_type::float64
	);
	cuda::mock_command_queue queue;

	CHECK_THROWS_AS(
		builder.build(
			ctf.operation,
			make_span(ctf.outputs),
			make_span(ctf.inputs),
			queue,
			nullptr
		),
		std::logic_error
	);
}

namespace
{

/// The arguments of a binder that reads a table: its values on the device.
using table_arguments = std::tuple<const float*>;

/// The values the last binder of a table was handed.
const float *bound_table = nullptr;

cuda::bound_core_map_launcher<1, 1> bind_table(
	const table_arguments &arguments
)
{
	bound_table = std::get<0>(arguments);
	return bind_nothing(test_arguments(0));
}

struct table_launchers
{
	using table_type = cuda::core_map_binder_table<table_arguments, 1, 1>;

	static const table_type& get() noexcept
	{
		static const table_type table = []
		{
			table_type result = {};
			result[static_cast<std::size_t>(numerical_type::float32)] =
				&bind_table;
			return result;
		}();

		return table;
	}
};

/// Keeps a table of the extent of the images in the cache.
struct table_arguments_reader
{
	table_arguments operator()(
		const em::ctf_2d_operation &operation,
		cuda::core_map_build_context &context
	) const
	{
		const auto extent = operation.get_parameters().get_extent();
		const auto table = cuda::find_device_table<float>(
			context.get_cache(),
			std::make_unique<typed_program_cache_key<std::size_t>>(extent),
			context.get_ordinal(),
			[extent]
			{
				return std::vector<float>(extent, 1.0f);
			}
		);
		return table_arguments(
			static_cast<const float*>(context.hold(table))
		);
	}
};

using table_builder = cuda::core_map_program_builder<
	em::ctf_2d_operation,
	table_launchers,
	table_arguments_reader
>;

} // anonymous namespace

TEST_CASE(
	"a core_map_program_builder should make the tables of its arguments on "
	"the device of the queue and keep them in the cache",
	"[core_map_program_builder]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const table_builder builder;
	const ctf_of_five_images ctf;
	cuda::cuda_command_queue queue(
		0,
		std::make_shared<cuda::pooled_event_recorder>(0),
		cuda::make_test_device_profile()
	);
	program_cache cache(4);
	bound_table = nullptr;

	const auto first = builder.build(
		ctf.operation,
		make_span(ctf.outputs),
		make_span(ctf.inputs),
		queue,
		&cache
	);
	const auto *first_table = bound_table;
	const auto second = builder.build(
		ctf.operation,
		make_span(ctf.outputs),
		make_span(ctf.inputs),
		queue,
		&cache
	);

	REQUIRE( first != nullptr );
	REQUIRE( first_table != nullptr );
	CHECK( bound_table == first_table );
	const auto kept =
		cache.touch(typed_program_cache_key<std::size_t>(6));
	REQUIRE( kept != nullptr );
	CHECK(
		static_cast<const cuda::device_table*>(kept.get())->get_data() ==
		first_table
	);
}

TEST_CASE(
	"a core_map_build_context should hold the tables it is handed until they "
	"are taken",
	"[core_map_build_context]"
)
{
	if (!cuda::has_test_device())
	{
		SKIP( "No CUDA capable device is available." );
	}

	const test_builder builder;
	const ctf_of_five_images ctf;
	const auto plan = builder.make_plan(
		ctf.operation,
		make_span(ctf.outputs),
		make_span(ctf.inputs)
	);
	cuda::mock_command_queue queue;
	cuda::core_map_build_context context(plan, queue, nullptr);
	const float value = 2.0f;
	auto table = std::make_shared<const cuda::device_table>(
		0,
		&value,
		sizeof(value)
	);

	CHECK( &context.get_plan() == &plan );
	CHECK( context.get_cache() == nullptr );
	CHECK_THROWS_AS( context.get_ordinal(), std::invalid_argument );
	CHECK( context.hold(table) == table->get_data() );
	const auto tables = context.take_tables();
	REQUIRE( tables.size() == 1 );
	CHECK( tables[0] == table );
	CHECK( context.take_tables().empty() );
}
