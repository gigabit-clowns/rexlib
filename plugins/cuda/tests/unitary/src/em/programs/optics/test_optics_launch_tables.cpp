// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include "../../../skeletons/elementwise/test_functor_launch_table.hpp"

#include <em/programs/optics/ctf_1d_launchers.hpp>
#include <em/programs/optics/ctf_2d_launchers.hpp>

#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/optics/ctf_1d_operation.hpp>
#include <rexlib/em/ops/optics/ctf_2d_operation.hpp>
#include <rexlib/em/ops/parameters/ctf_optics.hpp>

#include <vector>

using namespace rexlib;

TEST_CASE(
	"the launchers of ctf_1d should be those of the types it takes",
	"[optics][launch_table]"
)
{
	// The defocus and the phase shift of one spectrum of four frequencies.
	const auto count = cuda::check_launch_table(
		em::ctf_1d_operation(4, em::ctf_optics(300, 2.7, 0.1), 1.5),
		cuda::ctf_1d_launchers::get(),
		[] (numerical_type pivot)
		{
			return std::vector<numerical_type>{ pivot };
		},
		{ 2 }
	);

	// float32 and float64.
	CHECK( count == 2 );
}

TEST_CASE(
	"the launchers of ctf_2d should be those of the types it takes",
	"[optics][launch_table]"
)
{
	// The two defoci, the angle and the phase shift of one image.
	const auto count = cuda::check_launch_table(
		em::ctf_2d_operation(4, em::ctf_optics(300, 2.7, 0.1), 1.5),
		cuda::ctf_2d_launchers::get(),
		[] (numerical_type pivot)
		{
			return std::vector<numerical_type>{ pivot };
		},
		{ 4 }
	);

	// float32 and float64.
	CHECK( count == 2 );
}
