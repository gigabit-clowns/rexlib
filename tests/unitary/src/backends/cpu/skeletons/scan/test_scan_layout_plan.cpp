// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/scan/scan_layout_plan.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <stdexcept>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

operand_descriptor describe(const strided_layout &layout)
{
	return operand_descriptor(layout, numerical_type::float32, nullptr);
}

strided_layout make_contiguous(const std::vector<std::size_t> &extents)
{
	return strided_layout::make_contiguous_layout(make_span(extents));
}

// Plan the scan of a contiguous operand into another of the same extents.
scan_layout_plan make_plan(
	const std::vector<std::size_t> &extents,
	std::size_t axis,
	std::size_t minimum_slab_count
)
{
	const auto operand = describe(make_contiguous(extents));
	return scan_layout_plan(operand, operand, axis, minimum_slab_count);
}

// The strides of an operand, from the innermost axis of the layout to the
// outermost one.
std::vector<std::ptrdiff_t> get_strides(
	const joint_layout &layout,
	std::size_t operand
)
{
	const auto strides = layout.get_strides(operand);
	return std::vector<std::ptrdiff_t>(strides.begin(), strides.end());
}

} // anonymous namespace

TEST_CASE(
	"scan_layout_plan should scan lines along the most local axis",
	"[scan_layout_plan]"
)
{
	const auto plan = make_plan({ 3, 4 }, 1, 2);

	CHECK( plan.get_scan_count() == 4 );
	CHECK( plan.get_slab_count() == 1 );
	CHECK( plan.get_result_stride() == 1 );
	CHECK( plan.get_value_stride() == 1 );

	// The batch layout holds the result and the value.
	const auto &batch = plan.get_batch_layout();
	REQUIRE( batch.get_number_of_operands() == 2 );
	CHECK( batch.compute_element_count() == 3 );
	CHECK( get_strides(batch, 0) == std::vector<std::ptrdiff_t>{ 4 } );
	CHECK( get_strides(batch, 1) == std::vector<std::ptrdiff_t>{ 4 } );
}

TEST_CASE(
	"scan_layout_plan should make slabs of the axes more local than the "
	"scan axis",
	"[scan_layout_plan]"
)
{
	const auto plan = make_plan({ 2, 3, 128 }, 1, 64);

	CHECK( plan.get_scan_count() == 3 );
	CHECK( plan.get_slab_count() == 128 );
	CHECK( plan.get_result_stride() == 128 );
	CHECK( plan.get_value_stride() == 128 );
	CHECK( plan.get_batch_layout().compute_element_count() == 2 );
	CHECK(
		get_strides(plan.get_batch_layout(), 0) ==
		std::vector<std::ptrdiff_t>{ 384 }
	);

	// The seed layout holds the result and the value.
	const auto &seed = plan.get_seed_layout();
	REQUIRE( seed.get_number_of_operands() == 2 );
	CHECK( seed.compute_element_count() == 128 );
	CHECK( get_strides(seed, 0) == std::vector<std::ptrdiff_t>{ 1 } );
	CHECK( get_strides(seed, 1) == std::vector<std::ptrdiff_t>{ 1 } );

	// The step layout holds the result, the result before and the value.
	const auto &step = plan.get_step_layout();
	REQUIRE( step.get_number_of_operands() == 3 );
	CHECK( step.compute_element_count() == 128 );
	CHECK( get_strides(step, 0) == std::vector<std::ptrdiff_t>{ 1 } );
	CHECK( get_strides(step, 1) == std::vector<std::ptrdiff_t>{ 1 } );
	CHECK( get_strides(step, 2) == std::vector<std::ptrdiff_t>{ 1 } );
}

TEST_CASE(
	"scan_layout_plan should scan lines when a slab would hold few "
	"elements",
	"[scan_layout_plan]"
)
{
	SECTION( "fewer than the minimum" )
	{
		const auto plan = make_plan({ 4, 8 }, 0, 9);

		CHECK( plan.get_scan_count() == 4 );
		CHECK( plan.get_slab_count() == 1 );
		CHECK( plan.get_result_stride() == 8 );
		CHECK( plan.get_batch_layout().compute_element_count() == 8 );
		CHECK(
			get_strides(plan.get_batch_layout(), 0) ==
			std::vector<std::ptrdiff_t>{ 1 }
		);
	}

	SECTION( "as many as the minimum" )
	{
		const auto plan = make_plan({ 4, 8 }, 0, 8);

		CHECK( plan.get_slab_count() == 8 );
		CHECK( plan.get_batch_layout().compute_element_count() == 1 );
	}
}

TEST_CASE(
	"scan_layout_plan should tell the local axes by the strides of the "
	"result",
	"[scan_layout_plan]"
)
{
	// The transpose of 128 rows of 4 elements: its first axis is the local
	// one.
	const auto transposed = make_contiguous({ 128, 4 }).transpose();
	const auto operand = describe(transposed);

	SECTION( "along the first axis" )
	{
		const scan_layout_plan plan(operand, operand, 0, 64);

		CHECK( plan.get_scan_count() == 4 );
		CHECK( plan.get_slab_count() == 1 );
		CHECK( plan.get_result_stride() == 1 );
		CHECK( plan.get_batch_layout().compute_element_count() == 128 );
	}

	SECTION( "along the second axis" )
	{
		const scan_layout_plan plan(operand, operand, 1, 4);

		CHECK( plan.get_scan_count() == 128 );
		CHECK( plan.get_slab_count() == 4 );
		CHECK( plan.get_result_stride() == 4 );
		CHECK( plan.get_batch_layout().compute_element_count() == 1 );
	}
}

TEST_CASE(
	"scan_layout_plan should broadcast the value to the result",
	"[scan_layout_plan]"
)
{
	const auto result = describe(make_contiguous({ 3, 4 }));
	const auto value = describe(make_contiguous({ 1, 4 }));

	const scan_layout_plan plan(result, value, 0, 2);

	CHECK( plan.get_scan_count() == 3 );
	CHECK( plan.get_slab_count() == 4 );
	CHECK( plan.get_result_stride() == 4 );
	CHECK( plan.get_value_stride() == 0 );
}

TEST_CASE(
	"scan_layout_plan should plan empty operands",
	"[scan_layout_plan]"
)
{
	SECTION( "without slabs" )
	{
		const auto plan = make_plan({ 3, 0 }, 1, 2);

		CHECK( plan.get_scan_count() == 0 );
	}

	SECTION( "without batch elements" )
	{
		const auto plan = make_plan({ 0, 4 }, 1, 2);

		CHECK( plan.get_scan_count() == 4 );
		CHECK( plan.get_batch_layout().compute_element_count() == 0 );
	}

	SECTION( "with slabs of no elements" )
	{
		const auto plan = make_plan({ 3, 0 }, 0, 2);

		CHECK( plan.get_scan_count() == 3 );
		CHECK( plan.get_slab_count() == 1 );
		CHECK( plan.get_batch_layout().compute_element_count() == 0 );
	}
}

TEST_CASE(
	"scan_layout_plan should reject an axis beyond the rank",
	"[scan_layout_plan]"
)
{
	CHECK_THROWS_AS( make_plan({ 3, 4 }, 2, 2), std::out_of_range );
}
