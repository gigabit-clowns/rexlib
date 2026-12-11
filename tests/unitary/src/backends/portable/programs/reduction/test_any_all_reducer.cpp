// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/backends/portable/programs/reduction/all_reducer.hpp>
#include <rexlib/backends/portable/programs/reduction/any_reducer.hpp>

#include <complex>
#include <limits>

using namespace rexlib::portable;

TEST_CASE(
	"any_reducer and all_reducer should lift whether an element is set",
	"[any_reducer][all_reducer]"
)
{
	const any_reducer any;
	const all_reducer all;
	const auto nan = std::numeric_limits<double>::quiet_NaN();

	CHECK( any.lift<bool>(3) );
	CHECK_FALSE( any.lift<bool>(0) );
	CHECK_FALSE( all.lift<bool>(-0.0) );
	CHECK( all.lift<bool>(nan) );
	CHECK( any.lift<bool>(std::complex<float>(0.0F, 2.0F)) );
	CHECK_FALSE( all.lift<bool>(std::complex<float>(0.0F, 0.0F)) );
}

TEST_CASE(
	"any_reducer should merge as a disjunction, from false",
	"[any_reducer]"
)
{
	const any_reducer reducer;

	CHECK_FALSE( reducer.merge(false, false) );
	CHECK( reducer.merge(true, false) );
	CHECK( reducer.merge(false, true) );
	CHECK_FALSE( reducer.identity<bool>() );
	CHECK( reducer.finalize(true, 3) );
}

TEST_CASE(
	"all_reducer should merge as a conjunction, from true",
	"[all_reducer]"
)
{
	const all_reducer reducer;

	CHECK( reducer.merge(true, true) );
	CHECK_FALSE( reducer.merge(true, false) );
	CHECK_FALSE( reducer.merge(false, true) );
	CHECK( reducer.identity<bool>() );
	CHECK_FALSE( reducer.finalize(false, 3) );
}
