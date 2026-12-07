// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/programs/power/softmax/softmax_statistics.hpp>

using namespace rexlib::cpu;

TEST_CASE(
	"softmax_statistics should hold the largest element and the divisor",
	"[softmax_statistics]"
)
{
	const softmax_statistics statistics(3.0, 2.5);

	CHECK( statistics.get_largest() == 3.0 );
	CHECK( statistics.get_divisor() == 2.5 );
}
