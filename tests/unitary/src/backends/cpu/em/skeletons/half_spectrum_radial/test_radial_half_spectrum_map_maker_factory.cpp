// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>

#include <backends/cpu/em/skeletons/half_spectrum_radial/radial_half_spectrum_map_maker_factory.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/indices/element_index_tags.hpp>
#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>

#include <rexlib/core/meta/type_list.hpp>
#include <rexlib/em/ops/spectrum/radial_half_spectrum_2d_operation.hpp>
#include <rexlib/em/ops/spectrum/radial_half_spectrum_3d_operation.hpp>

#include "fixtures/half_spectrum_cases.hpp"

#include <array>
#include <cstddef>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

TEST_CASE(
	"radial_half_spectrum_map_maker_factory should make the maker of the "
	"extent of the operation",
	"[radial_half_spectrum_map_maker_factory]"
)
{
	using operation_type = em::radial_half_spectrum_3d_operation;
	const auto plan = make_core_plan<operation_type>(
		{ 6, 6, 4 }, { 4 }, multidimensional_index_tag()
	);
	const radial_half_spectrum_map_maker_factory factory{};

	const auto maker = factory(
		operation_type(6),
		type_list<double>(),
		type_list<double>(),
		plan
	);

	// The frequency (-3, 0, 0) of an extent of 6 lies on the shell 3.
	const std::vector<double> profile = { 1, 2, 3, 4 };
	const std::array<std::ptrdiff_t, 3> position = {{ 3, 0, 0 }};
	const auto map = maker.make_map(
		std::tuple<const double*>(profile.data())
	);
	std::vector<double> values(2, -1.0);
	map(
		std::make_tuple(values.data()),
		std::make_tuple(contiguous_stride_tag()),
		values.size(),
		multidimensional_index(3, 2).rebased(position.data())
	);

	CHECK( values == std::vector<double>({ 4, 4 }) );
}

TEST_CASE(
	"radial_half_spectrum_map_maker_factory should make the maker of an "
	"image",
	"[radial_half_spectrum_map_maker_factory]"
)
{
	using operation_type = em::radial_half_spectrum_2d_operation;
	const auto plan = make_core_plan<operation_type>(
		{ 7, 4 }, { 4 }, multidimensional_index_tag()
	);
	const radial_half_spectrum_map_maker_factory factory{};

	const auto maker = factory(
		operation_type(7),
		type_list<float>(),
		type_list<float>(),
		plan
	);

	// The row 5 of an extent of 7 holds the frequency -2.
	const std::vector<float> profile = { 1, 2, 3, 4 };
	const std::array<std::ptrdiff_t, 2> position = {{ 5, 0 }};
	const auto map = maker.make_map(std::tuple<const float*>(profile.data()));
	std::vector<float> values(4, -1.0F);
	map(
		std::make_tuple(values.data()),
		std::make_tuple(contiguous_stride_tag()),
		values.size(),
		multidimensional_index(2, 1).rebased(position.data())
	);

	CHECK( values == std::vector<float>({ 3, 3, 4, 0 }) );
}
