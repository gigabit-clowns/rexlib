// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <rexlib/core/dispatch/reduction_counter.hpp>

#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <vector>

using namespace rexlib;

TEST_CASE(
	"make_reduction_counter should count every reduced axis once, in "
	"ascending order",
	"[reduction_counter]"
)
{
	const std::array<std::size_t, 4> axes = {{ 2, 0, 2, 1 }};

	CHECK(
		make_reduction_counter(make_span(axes)) ==
		std::vector<std::size_t>{ 0, 1, 2 }
	);
}

TEST_CASE(
	"make_reduction_counter should count nothing when nothing is reduced",
	"[reduction_counter]"
)
{
	CHECK( make_reduction_counter(span<const std::size_t>()).empty() );
}
