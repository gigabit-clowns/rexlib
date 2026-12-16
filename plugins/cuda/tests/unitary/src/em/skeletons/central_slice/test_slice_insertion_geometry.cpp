// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <em/skeletons/central_slice/slice_insertion_geometry.hpp>

#include <rexlib/backends/portable/em/programs/projection/slice_frame.hpp>

#include <cstdint>

using namespace rexlib;
using namespace rexlib::cuda;

TEMPLATE_TEST_CASE(
	"make_slice_insertion_geometry should round the steps and widen the "
	"window's reach",
	"[slice_insertion_geometry]",
	float,
	double
)
{
	const portable::slice_frame frame({{ 0.6, 0.8, 0 }}, {{ 0, 0, 1 }}, 2.0);

	const auto geometry =
		make_slice_insertion_geometry<TestType>(frame, 8, 16, 1.5);

	CHECK( geometry.active == 1 );
	CHECK( geometry.rank == 2 );
	CHECK( geometry.x_step[0] == static_cast<TestType>(1.2) );
	CHECK( geometry.x_step[2] == TestType(0) );
	CHECK( geometry.inverse_x_step[2] == TestType(0) );
	CHECK( geometry.reach > TestType(1.5) );
	CHECK( geometry.reach < TestType(1.5001) );
	// The normal is (0.8, -0.6, 0), up to its sign.
	CHECK( geometry.normal[2] == TestType(0) );
}

TEMPLATE_TEST_CASE(
	"make_slice_insertion_geometry should take parallel or null steps as no "
	"plane",
	"[slice_insertion_geometry]",
	float,
	double
)
{
	const portable::slice_frame parallel(
		{{ 0.6, 0.8, 0 }}, {{ -1.2, -1.6, 0 }}, 1.0
	);
	const portable::slice_frame null({{ 0, 0, 0 }}, {{ 0, 0, 0 }}, 1.0);

	CHECK(
		make_slice_insertion_geometry<TestType>(parallel, 8, 8, 1.0).rank == 0
	);
	CHECK( make_slice_insertion_geometry<TestType>(null, 8, 8, 1.0).rank == 0 );
	CHECK(
		make_slice_insertion_geometry<TestType>(null, 8, 8, 1.0).active == 1
	);
}

TEMPLATE_TEST_CASE(
	"slice_meets_box should reject a box beyond the plane or the disc of "
	"the slice",
	"[slice_insertion_geometry]",
	float,
	double
)
{
	// The plane z = 0, of radius 4.5 voxels.
	const portable::slice_frame frame({{ 1, 0, 0 }}, {{ 0, 1, 0 }}, 1.0);
	const auto geometry =
		make_slice_insertion_geometry<TestType>(frame, 8, 16, 1.0);
	const std::int32_t low[3] = { -2, -2, -1 };
	const std::int32_t high[3] = { 2, 2, 1 };
	const std::int32_t above_low[3] = { -2, -2, 2 };
	const std::int32_t above_high[3] = { 2, 2, 3 };
	const std::int32_t beyond_low[3] = { 6, -2, -1 };
	const std::int32_t beyond_high[3] = { 7, 2, 1 };

	CHECK( slice_meets_box(geometry, low, high) );
	CHECK_FALSE( slice_meets_box(geometry, above_low, above_high) );
	CHECK_FALSE( slice_meets_box(geometry, beyond_low, beyond_high) );
}
