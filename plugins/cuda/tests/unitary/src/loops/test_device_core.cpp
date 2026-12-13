// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <loops/device_core.hpp>

#include <rexlib/core/span.hpp>

#include <array>
#include <cstddef>
#include <stdexcept>

using namespace rexlib;

TEST_CASE(
	"make_device_core should keep the extents and give the strides in bytes",
	"[device_core]"
)
{
	const std::array<std::size_t, 2> extents = {{ 3, 4 }};
	const std::array<std::ptrdiff_t, 2> strides = {{ -4, 1 }};

	const auto core = cuda::make_device_core(
		make_span(extents),
		make_span(strides),
		8
	);

	REQUIRE( core.get_rank() == 2 );
	CHECK( core.get_extent(0) == 3 );
	CHECK( core.get_extent(1) == 4 );
	CHECK( core.get_stride(0) == -32 );
	CHECK( core.get_stride(1) == 8 );
}

TEST_CASE(
	"make_device_core should make a core without axes",
	"[device_core]"
)
{
	const auto core = cuda::make_device_core(
		span<const std::size_t>(),
		span<const std::ptrdiff_t>(),
		4
	);

	CHECK( core.get_rank() == 0 );
}

TEST_CASE(
	"make_device_core should refuse a core of too many axes, or strides "
	"that do not match the extents",
	"[device_core]"
)
{
	const std::array<std::size_t, cuda::device_core::max_rank + 1> extents =
		{};
	const std::array<std::ptrdiff_t, cuda::device_core::max_rank + 1>
		strides = {};

	CHECK_THROWS_AS(
		cuda::make_device_core(make_span(extents), make_span(strides), 4),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		cuda::make_device_core(
			make_span(extents.data(), 2),
			make_span(strides.data(), 1),
			4
		),
		std::invalid_argument
	);
}
