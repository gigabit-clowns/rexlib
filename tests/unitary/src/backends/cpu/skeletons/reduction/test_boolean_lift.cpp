// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/reduction/boolean_lift.hpp>

#include <complex>

using namespace rexlib::cpu;

TEST_CASE(
	"boolean_lift should enter an element as its truth value",
	"[boolean_lift]"
)
{
	CHECK( boolean_lift::apply<bool>(3) );
	CHECK( boolean_lift::apply<bool>(-0.5F) );
	CHECK( boolean_lift::apply<bool>(std::complex<double>(0.0, 2.0)) );
	CHECK_FALSE( boolean_lift::apply<bool>(0) );
	CHECK_FALSE( boolean_lift::apply<bool>(0.0) );
}
