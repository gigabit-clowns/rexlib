// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/loops/reduction_kernel_traits.hpp>

#include <backends/cpu/config.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/core/platform/constexpr.hpp>

#include <cstddef>
#include <cstdint>

using namespace rexlib;
using namespace rexlib::cpu;

namespace
{

// A kernel that says nothing about its fold and supplies no identity.
struct silent_kernel
{
};

struct reassociable_kernel
{
	static REXLIB_CONST_CONSTEXPR bool reassociable_fold = true;

	void identity(double &accumulator) const noexcept
	{
		accumulator = 0.0;
	}
};

struct ordered_kernel
{
	static REXLIB_CONST_CONSTEXPR bool reassociable_fold = false;
};

} // anonymous namespace

TEST_CASE(
	"accumulator_footprint should add up the sizes of the accumulators",
	"[reduction_kernel_traits]"
)
{
	STATIC_REQUIRE( accumulator_footprint<type_list<>>::value == 0 );
	STATIC_REQUIRE(
		accumulator_footprint<type_list<double>>::value == sizeof(double)
	);
	STATIC_REQUIRE(
		accumulator_footprint<type_list<double, std::uint8_t>>::value ==
		sizeof(double) + sizeof(std::uint8_t)
	);
}

TEST_CASE(
	"clamp_count should bring a count within its bounds",
	"[reduction_kernel_traits]"
)
{
	STATIC_REQUIRE( detail::clamp_count(5, 2, 8) == 5 );
	STATIC_REQUIRE( detail::clamp_count(1, 2, 8) == 2 );
	STATIC_REQUIRE( detail::clamp_count(9, 2, 8) == 8 );
	STATIC_REQUIRE( detail::clamp_count(2, 2, 8) == 2 );
	STATIC_REQUIRE( detail::clamp_count(8, 2, 8) == 8 );
}

TEST_CASE(
	"reduction_tile_size should fit the accumulators of a tile in its "
	"budget, within the bounds of a tile",
	"[reduction_kernel_traits]"
)
{
	using small_type = type_list<double>;
	STATIC_REQUIRE(
		reduction_tile_size<small_type>::value ==
		detail::clamp_count(
			REXLIB_REDUCTION_TILE_BUDGET / sizeof(double),
			REXLIB_MINIMUM_REDUCTION_TILE_SIZE,
			REXLIB_MAXIMUM_REDUCTION_TILE_SIZE
		)
	);

	// Accumulators twice the size leave room for no more of them.
	using large_type = type_list<double, double>;
	STATIC_REQUIRE(
		reduction_tile_size<large_type>::value <=
		reduction_tile_size<small_type>::value
	);
	STATIC_REQUIRE(
		reduction_tile_size<large_type>::value >=
		REXLIB_MINIMUM_REDUCTION_TILE_SIZE
	);
}

TEST_CASE(
	"reduction_fold_lane_count and reduction_strip_block_size should stay "
	"within their bounds",
	"[reduction_kernel_traits]"
)
{
	using accumulators_type = type_list<double, std::size_t>;

	STATIC_REQUIRE(
		reduction_fold_lane_count<accumulators_type>::value >=
		REXLIB_MINIMUM_REDUCTION_FOLD_LANES
	);
	STATIC_REQUIRE(
		reduction_fold_lane_count<accumulators_type>::value <=
		REXLIB_MAXIMUM_REDUCTION_FOLD_LANES
	);
	STATIC_REQUIRE(
		reduction_strip_block_size<accumulators_type>::value >=
		REXLIB_MINIMUM_REDUCTION_STRIP_BLOCK
	);
	STATIC_REQUIRE(
		reduction_strip_block_size<accumulators_type>::value <=
		REXLIB_MAXIMUM_REDUCTION_STRIP_BLOCK
	);
}

TEST_CASE(
	"has_reduction_identity should tell whether a kernel supplies an "
	"identity for its accumulators",
	"[reduction_kernel_traits]"
)
{
	STATIC_REQUIRE(
		has_reduction_identity<reassociable_kernel, type_list<double>>::value
	);
	STATIC_REQUIRE(
		!has_reduction_identity<silent_kernel, type_list<double>>::value
	);
}

TEST_CASE(
	"has_reassociable_fold should read what a kernel declares, and take "
	"silence as no",
	"[reduction_kernel_traits]"
)
{
	STATIC_REQUIRE( has_reassociable_fold<reassociable_kernel>::value );
	STATIC_REQUIRE( !has_reassociable_fold<ordered_kernel>::value );
	STATIC_REQUIRE( !has_reassociable_fold<silent_kernel>::value );
}
