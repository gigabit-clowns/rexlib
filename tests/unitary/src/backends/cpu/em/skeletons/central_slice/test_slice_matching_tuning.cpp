// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>

#include <backends/cpu/config.hpp>

using namespace rexlib::cpu;

TEST_CASE(
	"slice_matching_tuning should default to the values the configuration "
	"states",
	"[slice_matching_tuning]"
)
{
	const slice_matching_tuning tuning;

	CHECK(
		tuning.get_transfer_byte_budget() ==
		REXLIB_SLICE_MATCHING_TRANSFER_BYTE_BUDGET
	);
	CHECK(
		tuning.get_sum_byte_budget() ==
		REXLIB_SLICE_MATCHING_SUM_BYTE_BUDGET
	);
	CHECK(
		tuning.get_slices_per_thread() ==
		REXLIB_SLICE_MATCHING_SLICES_PER_THREAD
	);
}

TEST_CASE(
	"slice_matching_tuning should keep the values it was given",
	"[slice_matching_tuning]"
)
{
	const slice_matching_tuning tuning(4096, 512, 3);

	CHECK( tuning.get_transfer_byte_budget() == 4096 );
	CHECK( tuning.get_sum_byte_budget() == 512 );
	CHECK( tuning.get_slices_per_thread() == 3 );
}
