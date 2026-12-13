// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <skeletons/fourier/fourier_plan.hpp>

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using cuda::fourier_buffer;
using cuda::fourier_plan;
using cuda::fourier_transform_geometry;
using cuda::kernel_layout;

namespace
{

using extents_type = std::vector<std::size_t>;
using strides_type = std::vector<std::ptrdiff_t>;
using axes_type = std::vector<std::size_t>;
using embed_type = std::array<std::int64_t, 3>;

/// The size of a complex float32.
constexpr std::size_t complex_size = 8;

strided_layout make_contiguous(const extents_type &extents)
{
	return strided_layout::make_contiguous_layout(make_span(extents));
}

strided_layout make_custom(
	const extents_type &extents,
	const strides_type &strides,
	std::ptrdiff_t offset = 0
)
{
	return strided_layout::make_custom_layout(
		make_span(extents),
		make_span(strides),
		offset
	);
}

fourier_plan plan_of(
	const strided_layout &output,
	const strided_layout &input,
	const axes_type &axes,
	std::size_t input_element_size = complex_size
)
{
	return fourier_plan(
		output,
		input,
		make_span(axes),
		complex_size,
		input_element_size
	);
}

/// The geometry of a plan, which must have a transform.
const fourier_transform_geometry& geometry_of(const fourier_plan &plan)
{
	REQUIRE( plan.get_geometry() != nullptr );
	return *plan.get_geometry();
}

/// The copy of the input of a plan, which must have one.
const kernel_layout& copy_in_of(const fourier_plan &plan)
{
	REQUIRE( plan.get_copy_in() != nullptr );
	return *plan.get_copy_in();
}

/// The copy out of a plan, which must have one.
const kernel_layout& copy_out_of(const fourier_plan &plan)
{
	REQUIRE( plan.get_copy_out() != nullptr );
	return *plan.get_copy_out();
}

} // anonymous namespace

TEST_CASE(
	"a fourier_plan should transform contiguous operands where they are, in "
	"one batch",
	"[fourier_plan]"
)
{
	const auto layout = make_contiguous({ 4, 6 });
	const auto plan = plan_of(layout, layout, { 0, 1 });

	REQUIRE( plan.get_geometry() != nullptr );
	CHECK( plan.get_sample_count() == 24 );
	CHECK( plan.get_transform_source() == fourier_buffer::input );
	CHECK( plan.get_transform_destination() == fourier_buffer::output );
	CHECK( plan.get_launch_count() == 1 );
	CHECK( plan.get_source_offset(0) == 0 );
	CHECK( plan.get_destination_offset(0) == 0 );
	CHECK( plan.get_copy_in() == nullptr );
	CHECK( plan.get_copy_out() == nullptr );
	CHECK( plan.get_scratch_size() == 0 );

	const auto &geometry = geometry_of(plan);
	CHECK( geometry.get_rank() == 2 );
	CHECK( geometry.get_extents() == embed_type{{ 4, 6, 1 }} );
	CHECK( geometry.get_batch() == 1 );
	CHECK( geometry.get_input().get_embed() == embed_type{{ 4, 6, 1 }} );
	CHECK( geometry.get_input().get_stride() == 1 );
	CHECK( geometry.get_input().get_distance() == 24 );
	CHECK( geometry.get_output() == geometry.get_input() );
}

TEST_CASE(
	"a fourier_plan should transform the axes in the order of the output's "
	"strides, whatever order they are named in",
	"[fourier_plan]"
)
{
	const auto layout = make_contiguous({ 4, 6 });
	const auto named = plan_of(layout, layout, { 0, 1 });
	const auto reversed = plan_of(layout, layout, { 1, 0 });

	CHECK( geometry_of(named) == geometry_of(reversed) );
}

TEST_CASE(
	"a fourier_plan should coalesce the batch axes into the library's batch",
	"[fourier_plan]"
)
{
	const auto layout = make_contiguous({ 3, 4, 6 });
	const auto plan = plan_of(layout, layout, { 2 });

	const auto &geometry = geometry_of(plan);
	CHECK( geometry.get_rank() == 1 );
	CHECK( geometry.get_extents() == embed_type{{ 6, 1, 1 }} );
	CHECK( geometry.get_batch() == 12 );
	CHECK( geometry.get_input().get_stride() == 1 );
	CHECK( geometry.get_input().get_distance() == 6 );
	CHECK( plan.get_launch_count() == 1 );
}

TEST_CASE(
	"a fourier_plan should transform along an outer axis with the batch "
	"interleaved",
	"[fourier_plan]"
)
{
	const auto layout = make_contiguous({ 6, 5 });
	const auto plan = plan_of(layout, layout, { 0 });

	const auto &geometry = geometry_of(plan);
	CHECK( geometry.get_rank() == 1 );
	CHECK( geometry.get_batch() == 5 );
	CHECK( geometry.get_input().get_stride() == 5 );
	CHECK( geometry.get_input().get_distance() == 1 );
	CHECK( plan.get_copy_in() == nullptr );
}

TEST_CASE(
	"a fourier_plan should transform a padded operand where it is",
	"[fourier_plan]"
)
{
	// Rows of 6 elements 8 apart.
	const auto layout = make_custom({ 4, 6 }, { 8, 1 });
	const auto plan = plan_of(layout, layout, { 0, 1 });

	const auto &geometry = geometry_of(plan);
	CHECK( geometry.get_input().get_embed() == embed_type{{ 4, 8, 1 }} );
	CHECK( geometry.get_input().get_stride() == 1 );
	CHECK( plan.get_copy_in() == nullptr );
}

TEST_CASE(
	"a fourier_plan should copy an input whose strides do not nest into the "
	"output, and transform it there",
	"[fourier_plan]"
)
{
	const auto output = make_contiguous({ 4, 6 });

	SECTION( "a transposed input" )
	{
		const auto plan = plan_of(output, make_custom({ 4, 6 }, { 1, 4 }), {
			0, 1
		});

		REQUIRE( plan.get_copy_in() != nullptr );
		CHECK( plan.get_copy_in_destination() == fourier_buffer::output );
		CHECK( copy_in_of(plan).get_element_count() == 24 );
		CHECK( plan.get_transform_source() == fourier_buffer::output );
		CHECK( plan.get_transform_destination() == fourier_buffer::output );
		CHECK( geometry_of(plan).get_input() ==
			geometry_of(plan).get_output() );
		CHECK( plan.get_copy_out() == nullptr );
		CHECK( plan.get_scratch_size() == 0 );
	}

	SECTION( "a reversed input" )
	{
		const auto plan = plan_of(
			output,
			make_custom({ 4, 6 }, { -6, -1 }, 23),
			{ 0, 1 }
		);

		CHECK( plan.get_copy_in() != nullptr );
		CHECK( plan.get_transform_source() == fourier_buffer::output );
	}

	SECTION( "a real input" )
	{
		const auto plan = plan_of(output, make_contiguous({ 4, 6 }), {
			0, 1
		}, 4);

		CHECK( plan.get_copy_in() != nullptr );
		CHECK( plan.get_copy_in_destination() == fourier_buffer::output );
		CHECK( plan.get_transform_source() == fourier_buffer::output );
	}
}

TEST_CASE(
	"a fourier_plan should copy an input broadcast along the batch into the "
	"output",
	"[fourier_plan]"
)
{
	const auto plan = plan_of(
		make_contiguous({ 3, 6 }),
		make_custom({ 3, 6 }, { 0, 1 }),
		{ 1 }
	);

	CHECK( plan.get_copy_in() != nullptr );
	CHECK( plan.get_transform_source() == fourier_buffer::output );
	CHECK( geometry_of(plan).get_batch() == 3 );
	CHECK( plan.get_launch_count() == 1 );
}

TEST_CASE(
	"a fourier_plan should stage an output whose strides do not nest",
	"[fourier_plan]"
)
{
	const auto output = make_custom({ 4, 6 }, { 7, 2 });

	SECTION( "from an input transformed where it is" )
	{
		const auto plan = plan_of(output, make_contiguous({ 4, 6 }), {
			0, 1
		});

		CHECK( plan.get_copy_in() == nullptr );
		CHECK( plan.get_transform_source() == fourier_buffer::input );
		CHECK( plan.get_transform_destination() == fourier_buffer::scratch );
		REQUIRE( plan.get_copy_out() != nullptr );
		CHECK( copy_out_of(plan).get_element_count() == 24 );
		CHECK( plan.get_scratch_size() == 24 * complex_size );
		CHECK( geometry_of(plan).get_output().get_embed() ==
			embed_type{{ 4, 6, 1 }} );
	}

	SECTION( "from an input that nests in an order of its own" )
	{
		// Column-major: the transform reads the input in its own order.
		const auto plan = plan_of(output, make_custom({ 4, 6 }, { 1, 4 }), {
			0, 1
		});

		CHECK( plan.get_copy_in() == nullptr );
		CHECK( plan.get_transform_source() == fourier_buffer::input );
		CHECK( plan.get_transform_destination() == fourier_buffer::scratch );
		CHECK( plan.get_copy_out() != nullptr );
		CHECK( geometry_of(plan).get_extents() == embed_type{{ 6, 4, 1 }} );
		CHECK( geometry_of(plan).get_input().get_stride() == 1 );
	}

	SECTION( "from an input that is staged too" )
	{
		// Strides that nest in no order.
		const auto plan = plan_of(output, make_custom({ 4, 6 }, { 7, 3 }), {
			0, 1
		});

		REQUIRE( plan.get_copy_in() != nullptr );
		CHECK( plan.get_copy_in_destination() == fourier_buffer::scratch );
		CHECK( plan.get_transform_source() == fourier_buffer::scratch );
		CHECK( plan.get_transform_destination() == fourier_buffer::scratch );
		CHECK( plan.get_copy_out() != nullptr );
		CHECK( plan.get_scratch_size() == 24 * complex_size );
	}
}

TEST_CASE(
	"a fourier_plan should walk the batch axes that do not coalesce on the "
	"host",
	"[fourier_plan]"
)
{
	// The first 4 rows of each of 3 blocks of 8 rows of 6 elements.
	const auto output = make_custom({ 3, 4, 6 }, { 48, 6, 1 }, 2);
	const auto input = make_contiguous({ 3, 4, 6 });
	const auto plan = plan_of(output, input, { 2 });

	const auto &geometry = geometry_of(plan);
	CHECK( geometry.get_batch() == 4 );
	CHECK( geometry.get_output().get_distance() == 6 );
	CHECK( geometry.get_input().get_distance() == 6 );
	REQUIRE( plan.get_launch_count() == 3 );
	CHECK( plan.get_copy_in() == nullptr );
	for (std::size_t launch = 0; launch < 3; ++launch)
	{
		const auto position = static_cast<std::int64_t>(launch);
		CHECK( plan.get_destination_offset(launch) ==
			(2 + position * 48) * 8 );
		CHECK( plan.get_source_offset(launch) == position * 24 * 8 );
	}
}

TEST_CASE(
	"a fourier_plan should leave out transformed axes of one element",
	"[fourier_plan]"
)
{
	const auto layout = make_contiguous({ 1, 6 });
	const auto plan = plan_of(layout, layout, { 0, 1 });

	CHECK( plan.get_sample_count() == 6 );
	CHECK( geometry_of(plan).get_rank() == 1 );
	CHECK( geometry_of(plan).get_extents() == embed_type{{ 6, 1, 1 }} );
}

TEST_CASE(
	"a fourier_plan should only copy when no axis is transformed",
	"[fourier_plan]"
)
{
	SECTION( "no axis named" )
	{
		const auto layout = make_contiguous({ 4, 6 });
		const auto plan = plan_of(layout, layout, {});

		CHECK( plan.get_geometry() == nullptr );
		CHECK( plan.get_sample_count() == 1 );
		REQUIRE( plan.get_copy_in() != nullptr );
		CHECK( plan.get_copy_in_destination() == fourier_buffer::output );
		CHECK( copy_in_of(plan).get_element_count() == 24 );
		CHECK( plan.get_launch_count() == 0 );
	}

	SECTION( "every named axis of one element" )
	{
		const auto layout = make_contiguous({ 1, 6 });
		const auto plan = plan_of(layout, layout, { 0 });

		CHECK( plan.get_geometry() == nullptr );
		CHECK( plan.get_copy_in() != nullptr );
	}
}

TEST_CASE(
	"a fourier_plan should plan nothing for operands without elements",
	"[fourier_plan]"
)
{
	const auto layout = make_contiguous({ 0, 6 });
	const auto plan = plan_of(layout, layout, { 1 });

	CHECK( plan.get_geometry() == nullptr );
	CHECK( plan.get_copy_in() == nullptr );
	CHECK( plan.get_copy_out() == nullptr );
	CHECK( plan.get_launch_count() == 0 );
	CHECK( plan.get_output_layout().get_launch_count() == 0 );
}

TEST_CASE(
	"a fourier_plan should displace the operands by their offsets, in bytes",
	"[fourier_plan]"
)
{
	const auto plan = plan_of(
		make_custom({ 4, 6 }, { 6, 1 }, 5),
		make_custom({ 4, 6 }, { 6, 1 }, 3),
		{ 0, 1 }
	);

	CHECK( plan.get_destination_offset(0) == 5 * 8 );
	CHECK( plan.get_source_offset(0) == 3 * 8 );
}

TEST_CASE(
	"a fourier_plan should turn away operands it cannot transform",
	"[fourier_plan]"
)
{
	const auto layout = make_contiguous({ 2, 2, 2, 2 });

	CHECK_THROWS_AS(
		plan_of(make_contiguous({ 4, 6 }), make_contiguous({ 4, 5 }), { 0 }),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		plan_of(make_contiguous({ 4, 6 }), make_contiguous({ 4, 6 }), { 2 }),
		std::out_of_range
	);
	CHECK_THROWS_AS(
		plan_of(layout, layout, { 0, 1, 2, 3 }),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		plan_of(make_contiguous({ 4, 0 }), make_contiguous({ 4, 0 }), { 1 }),
		std::invalid_argument
	);
}
