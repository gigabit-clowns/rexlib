// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/em/ops/parameters/weight_precision.hpp>

#include <sstream>
#include <string>

using namespace rexlib;
using namespace rexlib::em;

TEST_CASE(
	"to_string should name each weight_precision",
	"[weight_precision]"
)
{
	CHECK( std::string(to_string(weight_precision::exact)) == "exact" );
	CHECK( std::string(to_string(weight_precision::coarse)) == "coarse" );
}

TEST_CASE(
	"operator<< should write the name of a weight_precision",
	"[weight_precision]"
)
{
	std::ostringstream oss;
	oss << weight_precision::coarse;

	CHECK( oss.str() == "coarse" );
}
