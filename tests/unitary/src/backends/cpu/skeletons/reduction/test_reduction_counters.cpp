// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/skeletons/reduction/reduction_counters.hpp>

#include <backends/cpu/loops/indices/element_index_tags.hpp>

#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;

TEST_CASE(
	"make_reduction_counters should count nothing for no index",
	"[reduction_counters]"
)
{
	const std::array<std::size_t, 2> axes = {{ 2, 0 }};

	CHECK( make_reduction_counters(make_span(axes), no_index_tag()).empty() );
}

TEST_CASE(
	"make_reduction_counters should count every reduced axis for the linear "
	"index",
	"[reduction_counters]"
)
{
	const std::array<std::size_t, 3> axes = {{ 2, 0, 2 }};

	const auto counters =
		make_reduction_counters(make_span(axes), linear_index_tag());

	REQUIRE( counters.size() == 1 );
	CHECK( counters[0] == std::vector<std::size_t>{ 0, 2 } );
}

TEST_CASE(
	"make_reduction_counters should count each reduced axis alone for the "
	"coordinates",
	"[reduction_counters]"
)
{
	const std::array<std::size_t, 3> axes = {{ 3, 1, 3 }};

	const auto counters = make_reduction_counters(
		make_span(axes),
		multidimensional_index_tag()
	);

	REQUIRE( counters.size() == 2 );
	CHECK( counters[0] == std::vector<std::size_t>{ 1 } );
	CHECK( counters[1] == std::vector<std::size_t>{ 3 } );
}
