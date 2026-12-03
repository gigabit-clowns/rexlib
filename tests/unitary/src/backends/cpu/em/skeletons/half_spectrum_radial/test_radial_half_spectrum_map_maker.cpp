// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/radial_half_spectrum_map_maker.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <array>
#include <cstddef>
#include <tuple>
#include <vector>

using namespace rexlib::cpu;

TEST_CASE(
	"radial_half_spectrum_map_maker should make the map of the values "
	"placed at a batch element",
	"[radial_half_spectrum_map_maker]"
)
{
	const std::vector<double> profiles = {
		1, 2, 3, 4,
		5, 6, 7, 8
	};
	const radial_half_spectrum_map_maker maker(6, 1);
	const std::array<std::ptrdiff_t, 2> position = {{ 0, 0 }};

	const auto map = maker.make_map(
		std::tuple<const double*>(profiles.data() + 4)
	);

	std::vector<double> values(4, -1.0);
	map(
		std::make_tuple(values.data()),
		std::make_tuple(contiguous_stride_tag()),
		values.size(),
		multidimensional_index(2, 1).rebased(position.data())
	);

	CHECK( values == std::vector<double>({ 5, 6, 7, 8 }) );
}

TEST_CASE(
	"radial_half_spectrum_map_maker should hand the stride of the values to "
	"the map",
	"[radial_half_spectrum_map_maker]"
)
{
	const std::vector<float> profile = { 1, -9, -9, 2, -9, -9, 3 };
	const radial_half_spectrum_map_maker maker(4, 3);
	const std::array<std::ptrdiff_t, 2> position = {{ 0, 0 }};

	const auto map = maker.make_map(std::tuple<const float*>(profile.data()));

	std::vector<float> values(3, -1.0F);
	map(
		std::make_tuple(values.data()),
		std::make_tuple(contiguous_stride_tag()),
		values.size(),
		multidimensional_index(2, 1).rebased(position.data())
	);

	CHECK( values == std::vector<float>({ 1, 2, 3 }) );
}
