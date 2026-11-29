// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/reduction/sum_fold.hpp>

#include <cstdint>

using namespace rexlib::cpu;

TEST_CASE(
	"sum_fold should add an element to an accumulator",
	"[sum_fold]"
)
{
	const sum_fold fold;

	CHECK( fold(2, 5) == 7 );
	CHECK( fold(1.5, 0.25) == 1.75 );
	CHECK( fold(std::uint8_t(200), std::uint8_t(100)) == std::uint8_t(44) );
}

TEST_CASE(
	"sum_fold should add booleans as a disjunction",
	"[sum_fold]"
)
{
	const sum_fold fold;

	CHECK( fold(true, true) );
	CHECK( fold(false, true) );
	CHECK_FALSE( fold(false, false) );
}

TEST_CASE(
	"sum_fold should have zero as its identity",
	"[sum_fold]"
)
{
	CHECK( sum_fold::identity<int>() == 0 );
	CHECK( sum_fold::identity<double>() == 0.0 );
	CHECK_FALSE( sum_fold::identity<bool>() );
}
