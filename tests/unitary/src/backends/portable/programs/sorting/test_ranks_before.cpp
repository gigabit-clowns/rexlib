// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/sorting/larger_first.hpp>
#include <rexlib/backends/portable/programs/sorting/ranks_before.hpp>

#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"ranks_before should rank by the order whatever the positions",
	"[ranks_before]"
)
{
	const larger_first order;

	CHECK( ranks_before(order, 3, 9, 2, 0) );
	CHECK_FALSE( ranks_before(order, 2, 0, 3, 9) );
	CHECK( ranks_before(order, true, 5, false, 1) );
}

TEST_CASE(
	"ranks_before should rank elements the order ties by position",
	"[ranks_before]"
)
{
	const larger_first order;
	const auto nan = std::numeric_limits<float>::quiet_NaN();

	CHECK( ranks_before(order, 4, 1, 4, 2) );
	CHECK_FALSE( ranks_before(order, 4, 2, 4, 1) );
	CHECK( ranks_before(order, -0.0F, 0, 0.0F, 3) );
	CHECK_FALSE( ranks_before(order, 0.0F, 3, -0.0F, 0) );
	CHECK( ranks_before(order, -nan, 2, nan, 7) );
	CHECK_FALSE( ranks_before(order, nan, 7, -nan, 2) );
}

TEST_CASE(
	"ranks_before should not rank an element before itself",
	"[ranks_before]"
)
{
	const larger_first order;

	CHECK_FALSE( ranks_before(order, 4, 1, 4, 1) );
	CHECK_FALSE( ranks_before(order, false, 0, false, 0) );
}
