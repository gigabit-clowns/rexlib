// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/backend_priority.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <sstream>
#include <string>
#include <tuple>

using namespace rexlib;

TEST_CASE(
	"backend_priority comparison operators should order the priorities from "
	"unsupported to optimal",
	"[backend_priority]"
)
{
	backend_priority lower;
	backend_priority higher;
	std::tie(lower, higher) = GENERATE(
		table<backend_priority, backend_priority>({
			{ backend_priority::unsupported, backend_priority::fallback },
			{ backend_priority::fallback, backend_priority::normal },
			{ backend_priority::normal, backend_priority::optimal },
			{ backend_priority::unsupported, backend_priority::optimal }
		})
	);

	CHECK( lower < higher );
	CHECK( lower <= higher );
	CHECK_FALSE( lower > higher );
	CHECK_FALSE( lower >= higher );
	CHECK( higher > lower );
	CHECK( higher >= lower );
	CHECK_FALSE( higher < lower );
	CHECK_FALSE( higher <= lower );
}

TEST_CASE(
	"backend_priority comparison operators should treat a priority as equal "
	"to itself",
	"[backend_priority]"
)
{
	const auto priority = GENERATE(
		backend_priority::unsupported,
		backend_priority::fallback,
		backend_priority::normal,
		backend_priority::optimal
	);

	CHECK_FALSE( priority < priority );
	CHECK( priority <= priority );
	CHECK_FALSE( priority > priority );
	CHECK( priority >= priority );
}

TEST_CASE(
	"to_string and operator<< of a backend_priority should produce its name",
	"[backend_priority]"
)
{
	backend_priority priority;
	std::string expected;
	std::tie(priority, expected) = GENERATE(
		table<backend_priority, std::string>({
			{ backend_priority::unsupported, "unsupported" },
			{ backend_priority::fallback, "fallback" },
			{ backend_priority::normal, "normal" },
			{ backend_priority::optimal, "optimal" }
		})
	);

	std::ostringstream oss;
	oss << priority;

	CHECK( std::string(to_string(priority)) == expected );
	CHECK( oss.str() == expected );
}

TEST_CASE(
	"to_string of an out of range backend_priority should produce an empty "
	"string",
	"[backend_priority]"
)
{
	const auto priority = static_cast<backend_priority>(1);

	CHECK( std::string(to_string(priority)).empty() );
}
