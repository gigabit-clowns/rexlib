// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/radial_half_spectrum_map_kernel.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include "fixtures/half_spectrum_cases.hpp"

#include <array>
#include <cstddef>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

// The profile whose shell s holds 10 + s.
std::vector<double> make_profile(std::size_t extent)
{
	std::vector<double> profile(extent / 2 + 1);
	for (std::size_t shell = 0; shell < profile.size(); ++shell)
	{
		profile[shell] = 10.0 + static_cast<double>(shell);
	}
	return profile;
}

double expected_value(
	const std::vector<std::size_t> &indices,
	std::size_t extent
)
{
	const auto shell = reference_shell(indices, extent);
	return shell <= extent / 2 ? 10.0 + static_cast<double>(shell) : 0.0;
}

} // anonymous namespace

TEST_CASE(
	"radial_half_spectrum_map_kernel should write the value of the shell "
	"of every element along the last axis",
	"[radial_half_spectrum_map_kernel]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const auto extent = GENERATE(as<std::size_t>(), 1, 2, 8, 9);
	const auto extents = half_spectrum_extents(rank, extent);
	const auto profile = make_profile(extent);
	const radial_half_spectrum_map_kernel<double> kernel(
		profile.data(), 1, extent
	);

	const auto columns = extents.back();
	const auto rows = count_elements(extents) / columns;
	for (std::size_t row = 0; row < rows; ++row)
	{
		const auto first = unravel(row * columns, extents);
		const std::vector<std::ptrdiff_t> position(first.begin(), first.end());

		std::vector<double> values(columns, -1.0);
		kernel(
			std::make_tuple(values.data()),
			std::make_tuple(contiguous_stride_tag()),
			columns,
			multidimensional_index(rank, rank - 1).rebased(position.data())
		);

		for (std::size_t column = 0; column < columns; ++column)
		{
			auto indices = first;
			indices.back() = column;
			INFO( "extent " << extent << ", row " << row << ", " << column );
			CHECK( values[column] == expected_value(indices, extent) );
		}
	}
}

TEST_CASE(
	"radial_half_spectrum_map_kernel should start a run at any element of "
	"the last axis",
	"[radial_half_spectrum_map_kernel]"
)
{
	const std::size_t extent = 16;
	const auto profile = make_profile(extent);
	const radial_half_spectrum_map_kernel<double> kernel(
		profile.data(), 1, extent
	);
	const std::array<std::ptrdiff_t, 3> position = {{ 13, 2, 4 }};

	std::vector<double> values(5, -1.0);
	kernel(
		std::make_tuple(values.data()),
		std::make_tuple(contiguous_stride_tag()),
		values.size(),
		multidimensional_index(3, 2).rebased(position.data())
	);

	for (std::size_t i = 0; i < values.size(); ++i)
	{
		CHECK( values[i] == expected_value({ 13, 2, 4 + i }, extent) );
	}
}

TEST_CASE(
	"radial_half_spectrum_map_kernel should write a run along a leading "
	"axis, through the first negative frequency",
	"[radial_half_spectrum_map_kernel]"
)
{
	const auto extent = GENERATE(as<std::size_t>(), 8, 9);
	const auto inner_axis = GENERATE(as<std::size_t>(), 0, 1);
	const auto profile = make_profile(extent);
	const radial_half_spectrum_map_kernel<double> kernel(
		profile.data(), 1, extent
	);
	std::array<std::ptrdiff_t, 3> position = {{ 2, 3, 1 }};
	position[inner_axis] = 0;

	std::vector<double> values(2 * extent, -7.0);
	kernel(
		std::make_tuple(values.data()),
		std::make_tuple(std::ptrdiff_t(2)),
		extent,
		multidimensional_index(3, inner_axis).rebased(position.data())
	);

	for (std::size_t i = 0; i < extent; ++i)
	{
		std::vector<std::size_t> indices = { 2, 3, 1 };
		indices[inner_axis] = i;
		CHECK( values[2 * i] == expected_value(indices, extent) );
		CHECK( values[2 * i + 1] == -7.0 );
	}
}

TEST_CASE(
	"radial_half_spectrum_map_kernel should write a single element of a "
	"traversal without axes",
	"[radial_half_spectrum_map_kernel]"
)
{
	const std::size_t extent = 8;
	const auto profile = make_profile(extent);
	const radial_half_spectrum_map_kernel<double> kernel(
		profile.data(), 1, extent
	);
	const std::array<std::ptrdiff_t, 2> position = {{ 6, 3 }};

	double value = -1.0;
	kernel(
		std::make_tuple(&value),
		std::make_tuple(contiguous_stride_tag()),
		1,
		multidimensional_index(2, 2).rebased(position.data())
	);

	CHECK( value == expected_value({ 6, 3 }, extent) );
}

TEST_CASE(
	"radial_half_spectrum_map_kernel should read a strided profile",
	"[radial_half_spectrum_map_kernel]"
)
{
	const std::size_t extent = 8;
	const std::vector<float> profile = { 1, -9, 2, -9, 3, -9, 4, -9, 5, -9 };
	const radial_half_spectrum_map_kernel<float> kernel(
		profile.data(), 2, extent
	);
	const std::array<std::ptrdiff_t, 2> position = {{ 0, 0 }};

	std::vector<float> values(5, -1.0F);
	kernel(
		std::make_tuple(values.data()),
		std::make_tuple(contiguous_stride_tag()),
		values.size(),
		multidimensional_index(2, 1).rebased(position.data())
	);

	CHECK( values == std::vector<float>({ 1, 2, 3, 4, 5 }) );
}
