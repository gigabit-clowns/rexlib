// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_image_summer.hpp>

#include <backends/cpu/em/programs/reconstruction/insert_weighted_slices/spectrum_weight.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_insertion_layout_plan.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_sum_kernel.hpp>
#include <backends/cpu/em/skeletons/central_slice/summed_slice.hpp>

#include <rexlib/core/span.hpp>

#include "fixtures/slice_insertion_cases.hpp"

#include <array>
#include <complex>
#include <cstddef>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;

namespace
{

/**
 * @brief The plan of a table of weighted insertions.
 */
slice_insertion_layout_plan plan_of(const insertion_case<double> &data)
{
	const insertion_operands<double> operands(data, false);
	const std::vector<std::size_t> ranks = { 3, 3, 2, 2, 2, 1 };
	return slice_insertion_layout_plan(
		make_span(operands.get_output_descriptors()),
		make_span(operands.get_input_descriptors()),
		make_span(ranks),
		spectrum_weight::transform_index,
		span<const std::size_t>()
	);
}

using input_tuple = std::tuple<
	const std::complex<double>*,
	const double*,
	const std::complex<double>*,
	const double*,
	const double*,
	const double*
>;

/**
 * @brief The inputs of a table of weighted insertions.
 */
input_tuple inputs_of(const insertion_case<double> &data)
{
	return input_tuple(
		data.get_numerator().data(),
		data.get_denominator().data(),
		data.get_slices().data(),
		data.get_extra().data(),
		data.get_transforms().data(),
		data.get_radial().data()
	);
}

/**
 * @brief The offsets of the inputs of a table at one of its transforms.
 */
std::vector<std::ptrdiff_t> offsets_at(std::size_t transform)
{
	return { 0, 0, 0, 0, static_cast<std::ptrdiff_t>(12 * transform), 0 };
}

/**
 * @brief Whether two summed slices hold the same bits.
 */
bool identical_sums(
	const summed_slice<double> &a,
	const summed_slice<double> &b
)
{
	const auto n = a.get_extent();
	const auto h = n / 2 + 1;
	using complex_list = std::vector<std::complex<double>>;
	using real_list = std::vector<double>;
	return
		complex_list(a.get_numerator(), a.get_numerator() + n * h) ==
			complex_list(b.get_numerator(), b.get_numerator() + n * h) &&
		real_list(a.get_denominator(), a.get_denominator() + n * h) ==
			real_list(b.get_denominator(), b.get_denominator() + n * h) &&
		real_list(a.get_shells(), a.get_shells() + h) ==
			real_list(b.get_shells(), b.get_shells() + h) &&
		a.get_last_shell() == b.get_last_shell();
}

} // anonymous namespace

TEST_CASE(
	"slice_image_summer should add every image of a slice in their order",
	"[slice_image_summer]"
)
{
	const auto n = GENERATE(std::size_t(6), std::size_t(7));
	const std::size_t h = n / 2 + 1;
	const auto data =
		make_table<double>(insertion_variant::weighted, n, 2 * n, 11);
	const auto plan = plan_of(data);
	const auto inputs = inputs_of(data);
	const spectrum_weight::parameters_type parameters;

	summed_slice<double> expected(n);
	slice_sum_kernel<double, spectrum_weight> kernel(
		n,
		plan.get_input_core(2),
		plan.get_input_core(spectrum_weight::radial_index)
	);
	shift_phases<double> phases(n);
	phases.resize(1);
	phases.set_shift(0, 0.0, 0.0);
	const std::array<std::size_t, 1> shifts = {{ 0 }};
	const std::array<double, 1> weights = {{ 1.0 }};
	for (std::size_t image = 0; image < 2; ++image)
	{
		kernel.add(
			data.get_slices().data() + image * n * h,
			spectrum_weight::slice_state<double>(
				parameters,
				data.get_extra().data() + image * n * h,
				plan.get_input_core(3)
			),
			data.get_radial().data() + image * h,
			phases,
			make_span(shifts),
			make_span(weights),
			expected
		);
	}

	slice_image_summer<double, spectrum_weight> summer(plan, parameters);
	summed_slice<double> sum(n);
	const auto offsets = offsets_at(1);
	summer.sum(make_span(offsets), inputs, sum);

	CHECK( identical_sums(sum, expected) );
	CHECK( sum.get_last_shell() == static_cast<std::ptrdiff_t>(h) - 1 );
}

TEST_CASE(
	"slice_image_summer should discard what the sum held",
	"[slice_image_summer]"
)
{
	const std::size_t n = 6;
	const auto data =
		make_table<double>(insertion_variant::weighted, n, 12, 13);
	const auto plan = plan_of(data);
	const auto inputs = inputs_of(data);
	slice_image_summer<double, spectrum_weight> summer(
		plan, spectrum_weight::parameters_type()
	);
	const auto offsets = offsets_at(0);
	summed_slice<double> expected(n);
	summer.sum(make_span(offsets), inputs, expected);

	summed_slice<double> sum(n);
	summer.sum(make_span(offsets), inputs, sum);
	summer.sum(make_span(offsets), inputs, sum);

	CHECK( identical_sums(sum, expected) );
}

TEST_CASE(
	"slice_image_summer should leave the sum empty when no image has a "
	"shell to add",
	"[slice_image_summer]"
)
{
	const std::size_t n = 6;
	auto data = make_table<double>(insertion_variant::weighted, n, 12, 17);
	for (auto &weight : data.get_radial())
	{
		weight = 0.0;
	}
	const auto plan = plan_of(data);
	const auto inputs = inputs_of(data);
	slice_image_summer<double, spectrum_weight> summer(
		plan, spectrum_weight::parameters_type()
	);
	const auto offsets = offsets_at(2);

	summed_slice<double> sum(n);
	summer.sum(make_span(offsets), inputs, sum);

	CHECK( identical_sums(sum, summed_slice<double>(n)) );
}
