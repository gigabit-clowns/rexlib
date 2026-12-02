// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/libraries/eigen/gemm/dispatch_extent.hpp>

#include <cstddef>
#include <type_traits>
#include <utility>

using namespace rexlib::cpu;

namespace
{

// Tells which of the two calls of dispatch_extent it received, and with
// which extent.
struct extent_probe
{
	template <int N>
	std::pair<bool, std::size_t> operator()(
		std::integral_constant<int, N>
	) const noexcept
	{
		return { true, static_cast<std::size_t>(N) };
	}

	std::pair<bool, std::size_t> operator()(std::size_t value) const noexcept
	{
		return { false, value };
	}
};

} // anonymous namespace

TEST_CASE(
	"dispatch_extent should hand the extents one to four over as compile "
	"time constants",
	"[dispatch_extent]"
)
{
	for (std::size_t extent = 1; extent <= 4; ++extent)
	{
		const auto result = dispatch_extent(extent, extent_probe{});

		CHECK( result.first );
		CHECK( result.second == extent );
	}
}

TEST_CASE(
	"dispatch_extent should hand any other extent over as it arrived",
	"[dispatch_extent]"
)
{
	for (
		const std::size_t extent :
		{ std::size_t(0), std::size_t(5), std::size_t(100) }
	)
	{
		const auto result = dispatch_extent(extent, extent_probe{});

		CHECK_FALSE( result.first );
		CHECK( result.second == extent );
	}
}
