// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <loops/core_walk.hpp>
#include <loops/device_core.hpp>

#include <rexlib/core/span.hpp>

#include <cstddef>
#include <cstdint>
#include <set>
#include <stdexcept>
#include <vector>

using namespace rexlib;

namespace
{

cuda::device_core make_core(
	const std::vector<std::size_t> &extents,
	const std::vector<std::ptrdiff_t> &strides
)
{
	return cuda::make_device_core(make_span(extents), make_span(strides), 4);
}

} // anonymous namespace

TEST_CASE(
	"make_core_walk should walk a core innermost axis first, in the order "
	"of its memory",
	"[core_walk]"
)
{
	SECTION( "row-major" )
	{
		const auto walk = cuda::make_core_walk(make_core({ 4, 3 }, { 3, 1 }));

		REQUIRE( walk.get_rank() == 2 );
		CHECK( walk.get_axis(0) == 1 );
		CHECK( walk.get_extent(0) == 3 );
		CHECK( walk.get_axis(1) == 0 );
		CHECK( walk.get_extent(1) == 4 );
	}
	SECTION( "column-major" )
	{
		const auto walk = cuda::make_core_walk(make_core({ 4, 3 }, { 1, 4 }));

		REQUIRE( walk.get_rank() == 2 );
		CHECK( walk.get_axis(0) == 0 );
		CHECK( walk.get_axis(1) == 1 );
	}
	SECTION( "reversed, by the magnitude of the strides" )
	{
		const auto walk =
			cuda::make_core_walk(make_core({ 4, 3, 2 }, { -1, 8, -4 }));

		REQUIRE( walk.get_rank() == 3 );
		CHECK( walk.get_axis(0) == 0 );
		CHECK( walk.get_axis(1) == 2 );
		CHECK( walk.get_axis(2) == 1 );
	}
	SECTION( "the later axis first between equal strides" )
	{
		const auto walk = cuda::make_core_walk(make_core({ 4, 3 }, { 0, 0 }));

		REQUIRE( walk.get_rank() == 2 );
		CHECK( walk.get_axis(0) == 1 );
		CHECK( walk.get_axis(1) == 0 );
	}
}

TEST_CASE(
	"make_core_walk should leave out the axes of one position",
	"[core_walk]"
)
{
	const auto walk =
		cuda::make_core_walk(make_core({ 1, 5, 1 }, { 1000, 1, -7 }));

	REQUIRE( walk.get_rank() == 1 );
	CHECK( walk.get_axis(0) == 1 );
	CHECK( walk.get_count() == 5 );
	CHECK( walk.get_position(3) == cuda::core_walk::position_type{{ 0, 3, 0 }} );
}

TEST_CASE(
	"make_core_walk should walk a core of one position with no step",
	"[core_walk]"
)
{
	SECTION( "without axes" )
	{
		const auto walk = cuda::make_core_walk(make_core({}, {}));

		CHECK( walk.get_rank() == 0 );
		CHECK( walk.get_count() == 1 );
		CHECK( walk.get_position(0) == cuda::core_walk::position_type{} );
	}
	SECTION( "with axes of one position" )
	{
		const auto walk = cuda::make_core_walk(make_core({ 1, 1 }, { 9, 3 }));

		CHECK( walk.get_rank() == 0 );
		CHECK( walk.get_count() == 1 );
	}
}

TEST_CASE(
	"make_core_walk should count no position for an empty core",
	"[core_walk]"
)
{
	const auto walk = cuda::make_core_walk(make_core({ 3, 0 }, { 1, 3 }));

	CHECK( walk.get_count() == 0 );
}

TEST_CASE(
	"a core_walk should give every position of the core once, the innermost "
	"axis varying fastest",
	"[core_walk]"
)
{
	const auto walk =
		cuda::make_core_walk(make_core({ 2, 3, 4 }, { 1, 8, 2 }));
	REQUIRE( walk.get_count() == 24 );

	std::set<cuda::core_walk::position_type> seen;
	for (std::uint32_t number = 0; number < walk.get_count(); ++number)
	{
		const auto position = walk.get_position(number);
		CHECK( position[0] == number % 2 );
		CHECK( position[2] == number / 2 % 4 );
		CHECK( position[1] == number / 8 );
		seen.insert(position);
	}
	CHECK( seen.size() == 24 );
}

TEST_CASE(
	"make_core_walk should refuse a core of 2^32 positions or more",
	"[core_walk]"
)
{
	CHECK_NOTHROW(
		cuda::make_core_walk(make_core({ 65535, 65537 }, { 65537, 1 }))
	);
	CHECK_THROWS_AS(
		cuda::make_core_walk(make_core({ 65536, 65536 }, { 65536, 1 })),
		std::invalid_argument
	);
}
