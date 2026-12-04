// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_matching_tuning.hpp>

#include <backends/cpu/config.hpp>

using namespace rexlib::cpu;

TEST_CASE(
	"slice_matching_tuning should default to the value the configuration "
	"states",
	"[slice_matching_tuning]"
)
{
	const slice_matching_tuning tuning;

	CHECK(
		tuning.get_transfer_byte_budget() ==
		REXLIB_SLICE_MATCHING_TRANSFER_BYTE_BUDGET
	);
}

TEST_CASE(
	"slice_matching_tuning should keep the value it was given",
	"[slice_matching_tuning]"
)
{
	const slice_matching_tuning tuning(4096);

	CHECK( tuning.get_transfer_byte_budget() == 4096 );
}
