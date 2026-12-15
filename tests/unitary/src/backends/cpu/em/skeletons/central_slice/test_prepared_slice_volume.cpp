// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/prepared_slice_volume.hpp>

#include <backends/cpu/loops/loop_schedule.hpp>

#include "fixtures/slice_extraction_cases.hpp"

#include <array>
#include <complex>
#include <cstddef>
#include <limits>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

using complex_type = std::complex<double>;
using voxel_type = std::array<std::ptrdiff_t, 3>;

complex_type read(const prepared_slice_volume<double> &volume, voxel_type g)
{
	return volume.get_origin()[
		g[2] * volume.get_plane_stride() + g[1] * volume.get_row_stride() + g[0]
	];
}

} // anonymous namespace

TEST_CASE(
	"prepared_slice_volume should hold each voxel of the full spectrum "
	"with the phase of the volume, and 0 beyond half the extent",
	"[prepared_slice_volume]"
)
{
	const auto extent = GENERATE(as<std::size_t>(), 7, 8);
	const std::ptrdiff_t guard = 2;
	const auto half = static_cast<std::ptrdiff_t>(extent / 2);
	const auto values = make_half_spectrum(extent, 17);

	const auto volume = make_prepared_volume(
		values, extent, static_cast<std::size_t>(guard)
	);

	CHECK( volume.get_extent() == extent );
	CHECK( volume.get_guard() == 2 );
	const auto highest = half + guard;
	for (std::ptrdiff_t z = -highest; z <= highest; ++z)
	for (std::ptrdiff_t y = -highest; y <= highest; ++y)
	for (std::ptrdiff_t x = -guard; x <= highest; ++x)
	{
		const voxel_type g = {{ x, y, z }};
		INFO( "extent " << extent << " voxel " << x << ", " << y << ", " << z );
		const auto inside =
			std::abs(x) <= half && std::abs(y) <= half && std::abs(z) <= half;
		if (inside)
		{
			CHECK( std::abs(read(volume, g) - centred_voxel(values, extent, g))
				<= 1e-12 );
		}
		else
		{
			CHECK( read(volume, g) == complex_type() );
		}
	}
}

TEST_CASE(
	"prepared_slice_volume should read a volume through its strides",
	"[prepared_slice_volume]"
)
{
	const std::size_t extent = 8;
	const auto h = extent / 2 + 1;
	const auto values = make_half_spectrum(extent, 19);
	const auto expected = make_prepared_volume(values, extent, 1);

	// Every other element along each axis, backwards along y. The elements
	// in between are NaN.
	const auto row_size = 2 * h;
	const auto plane_size = 2 * extent * row_size;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	std::vector<complex_type> spread(
		2 * extent * plane_size, complex_type(nan, nan)
	);
	for (std::size_t z = 0; z < extent; ++z)
	for (std::size_t y = 0; y < extent; ++y)
	for (std::size_t x = 0; x < h; ++x)
	{
		const auto row = 2 * (extent - 1 - y);
		spread[2 * z * plane_size + row * row_size + 2 * x] =
			values[voxel_position(extent, z, y, x)];
	}
	prepared_slice_volume<double> volume(extent, 1);
	volume.fill(
		spread.data() + 2 * (extent - 1) * row_size,
		{{
			static_cast<std::ptrdiff_t>(2 * plane_size),
			-static_cast<std::ptrdiff_t>(2 * row_size),
			2
		}},
		loop_schedule()
	);

	const std::ptrdiff_t highest = 5;
	for (std::ptrdiff_t z = -highest; z <= highest; ++z)
	for (std::ptrdiff_t y = -highest; y <= highest; ++y)
	for (std::ptrdiff_t x = -1; x <= highest; ++x)
	{
		const voxel_type g = {{ x, y, z }};
		CHECK( read(volume, g) == read(expected, g) );
	}
}

TEST_CASE(
	"prepared_slice_volume should contain the boxes within its guard "
	"planes",
	"[prepared_slice_volume]"
)
{
	// h = 4 and 2 guard planes: x in [-2, 6], y and z in [-6, 6].
	const prepared_slice_volume<double> volume(8, 2);

	CHECK( volume.contains({{ -2, -6, -6 }}, 1) );
	CHECK( volume.contains({{ 5, 5, 5 }}, 2) );
	CHECK( volume.contains({{ -2, -6, 3 }}, 4) );
	CHECK_FALSE( volume.contains({{ -3, 0, 0 }}, 1) );
	CHECK_FALSE( volume.contains({{ 6, 0, 0 }}, 2) );
	CHECK_FALSE( volume.contains({{ 0, -7, 0 }}, 2) );
	CHECK_FALSE( volume.contains({{ 0, 0, 4 }}, 4) );
}
