// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/reduction/count_nonzero_reducer.hpp>

#include <complex>
#include <cstdint>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"count_nonzero_reducer should lift a set element to one and any other "
	"to zero",
	"[count_nonzero_reducer]"
)
{
	const count_nonzero_reducer reducer;
	const auto nan = std::numeric_limits<float>::quiet_NaN();

	CHECK( reducer.lift<std::int64_t>(-3) == 1 );
	CHECK( reducer.lift<std::int64_t>(0) == 0 );
	CHECK( reducer.lift<std::int64_t>(-0.0) == 0 );
	CHECK( reducer.lift<std::int64_t>(nan) == 1 );
	CHECK( reducer.lift<std::int64_t>(true) == 1 );
	CHECK(
		reducer.lift<std::int64_t>(std::complex<double>(0.0, -1.0)) == 1
	);
}

TEST_CASE(
	"count_nonzero_reducer should add its counts, from zero",
	"[count_nonzero_reducer]"
)
{
	const count_nonzero_reducer reducer;

	CHECK( reducer.merge(std::int64_t(2), std::int64_t(5)) == 7 );
	CHECK( reducer.identity<std::int64_t>() == 0 );
	CHECK( reducer.finalize(std::int64_t(4), 9) == 4 );
}
