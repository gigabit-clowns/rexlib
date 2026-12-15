// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_image_summer.hpp>

#include <backends/cpu/em/programs/reconstruction/insert_weighted_slices/spectrum_weight.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_insertion_operand_cores.hpp> // editorconfig-checker-disable-line
#include <backends/cpu/em/skeletons/central_slice/slice_sum_kernel.hpp>
#include <backends/cpu/em/skeletons/central_slice/summed_slice.hpp>

#include <rexlib/core/dispatch/slice_insertion_layout_plan.hpp>
#include <rexlib/core/span.hpp>

#include "fixtures/slice_insertion_cases.hpp"

#include <algorithm>
#include <array>
#include <complex>
#include <cstddef>
#include <limits>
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
	const std::vector<std::size_t> ranks = { 3, 3, 2, 2, 2, 1, 0, 1 };
	const std::array<std::size_t, 2> shift_inputs = {{
		spectrum_weight::shift_index, spectrum_weight::weight_index
	}};
	return slice_insertion_layout_plan(
		make_span(operands.get_output_descriptors()),
		make_span(operands.get_input_descriptors()),
		make_span(ranks),
		spectrum_weight::transform_index,
		make_span(shift_inputs)
	);
}

using input_tuple = std::tuple<
	const std::complex<double>*,
	const double*,
	const std::complex<double>*,
	const double*,
	const double*,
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
		data.get_shifts().data(),
		data.get_weights().data(),
		data.get_radial().data()
	);
}

/**
 * @brief The offsets of the inputs of a table at one of its transforms.
 */
std::vector<std::ptrdiff_t> offsets_at(std::size_t transform)
{
	return {
		0,
		0,
		0,
		0,
		static_cast<std::ptrdiff_t>(12 * transform),
		0,
		static_cast<std::ptrdiff_t>(2 * transform),
		0
	};
}

/**
 * @brief The phase factors of the two shifts of a table.
 */
shift_phases<double> phases_of(const insertion_case<double> &data)
{
	shift_phases<double> result(data.get_slice_extent());
	result.resize(2);
	result.set_shift(0, data.get_shifts()[0], data.get_shifts()[1]);
	result.set_shift(1, data.get_shifts()[2], data.get_shifts()[3]);
	return result;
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

/**
 * @brief Start the sum of a slice and add every row to it.
 */
void sum_slice(
	slice_image_summer<double, spectrum_weight> &summer,
	const std::vector<std::ptrdiff_t> &offsets,
	const input_tuple &inputs,
	summed_slice<double> &sum
)
{
	summer.start(make_span(offsets), inputs, sum);
	summer.add_rows(make_span(offsets), inputs, 0, sum.get_extent(), sum);
}

} // anonymous namespace

TEST_CASE(
	"slice_image_summer should add every image of a slice under its shifts "
	"and weights, in their order",
	"[slice_image_summer]"
)
{
	const auto n = GENERATE(std::size_t(6), std::size_t(7));
	const std::size_t h = n / 2 + 1;
	const auto data = make_hypothesis_table<double>(
		insertion_variant::weighted, n, 2 * n, 11
	);
	const auto plan = plan_of(data);
	const auto inputs = inputs_of(data);
	const spectrum_weight::parameters_type parameters;

	summed_slice<double> expected(n);
	slice_sum_kernel<double, spectrum_weight> kernel(
		n,
		get_input_core(plan, 2),
		get_input_core(plan, spectrum_weight::radial_index)
	);
	const auto phases = phases_of(data);
	const std::array<std::size_t, 2> shifts = {{ 0, 1 }};
	for (std::size_t image = 0; image < 2; ++image)
	{
		// The weights of the image at the second of the three transforms.
		const span<const double> weights(
			data.get_weights().data() + (image * 3 + 1) * 2, 2
		);
		kernel.add(
			data.get_slices().data() + image * n * h,
			spectrum_weight::slice_state<double>(
				parameters,
				data.get_extra().data() + image * n * h,
				get_input_core(plan, 3)
			),
			data.get_radial().data() + image * h,
			phases,
			make_span(shifts),
			weights,
			0,
			n,
			expected
		);
		expected.add_shells(data.get_radial().data() + image * h, 1);
	}

	slice_image_summer<double, spectrum_weight> summer(plan, parameters);
	summed_slice<double> sum(n);
	sum_slice(summer, offsets_at(1), inputs, sum);

	CHECK( identical_sums(sum, expected) );
	CHECK( sum.get_last_shell() == static_cast<std::ptrdiff_t>(h) - 1 );
}

TEST_CASE(
	"slice_image_summer should not read a shift whose weight is 0, nor an "
	"image without another shift",
	"[slice_image_summer]"
)
{
	const std::size_t n = 6;
	const std::size_t h = n / 2 + 1;
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	auto data = make_hypothesis_table<double>(
		insertion_variant::weighted, n, 12, 19
	);
	// At the first transform, both weights of the first image and the
	// first weight of the second image.
	data.get_weights()[0] = 0.0;
	data.get_weights()[1] = 0.0;
	data.get_weights()[6] = 0.0;
	std::fill_n(
		data.get_slices().begin(), n * h, std::complex<double>(nan, nan)
	);
	std::fill_n(data.get_radial().begin(), h, nan);
	std::fill_n(data.get_extra().begin(), n * h, nan);
	data.get_shifts()[0] = nan;
	const auto plan = plan_of(data);
	const auto inputs = inputs_of(data);
	const spectrum_weight::parameters_type parameters;

	summed_slice<double> expected(n);
	slice_sum_kernel<double, spectrum_weight> kernel(
		n,
		get_input_core(plan, 2),
		get_input_core(plan, spectrum_weight::radial_index)
	);
	shift_phases<double> phases(n);
	phases.resize(2);
	phases.set_shift(1, data.get_shifts()[2], data.get_shifts()[3]);
	const std::array<std::size_t, 1> shifts = {{ 1 }};
	const std::array<double, 1> weights = {{ data.get_weights()[7] }};
	kernel.add(
		data.get_slices().data() + n * h,
		spectrum_weight::slice_state<double>(
			parameters,
			data.get_extra().data() + n * h,
			get_input_core(plan, 3)
		),
		data.get_radial().data() + h,
		phases,
		make_span(shifts),
		make_span(weights),
		0,
		n,
		expected
	);
	expected.add_shells(data.get_radial().data() + h, 1);

	slice_image_summer<double, spectrum_weight> summer(plan, parameters);
	summed_slice<double> sum(n);
	sum_slice(summer, offsets_at(0), inputs, sum);

	CHECK( identical_sums(sum, expected) );
}

TEST_CASE(
	"slice_image_summer should discard what the sum held",
	"[slice_image_summer]"
)
{
	const std::size_t n = 6;
	const auto data = make_hypothesis_table<double>(
		insertion_variant::weighted, n, 12, 13
	);
	const auto plan = plan_of(data);
	const auto inputs = inputs_of(data);
	slice_image_summer<double, spectrum_weight> summer(
		plan, spectrum_weight::parameters_type()
	);
	const auto offsets = offsets_at(0);
	summed_slice<double> expected(n);
	sum_slice(summer, offsets, inputs, expected);

	summed_slice<double> sum(n);
	sum_slice(summer, offsets, inputs, sum);
	sum_slice(summer, offsets, inputs, sum);

	CHECK( identical_sums(sum, expected) );
}

TEST_CASE(
	"slice_image_summer should start a sum with the shells of the images "
	"that have a shift to add, and no sample",
	"[slice_image_summer]"
)
{
	const std::size_t n = 6;
	const std::size_t h = n / 2 + 1;
	auto data = make_hypothesis_table<double>(
		insertion_variant::weighted, n, 12, 23
	);
	// At the first transform the second image has no shift to add. The
	// first image has no sample in the shells 1 and 3.
	data.get_weights()[6] = 0.0;
	data.get_weights()[7] = 0.0;
	data.get_radial()[1] = 0.0;
	data.get_radial()[3] = 0.0;
	const auto plan = plan_of(data);
	const auto inputs = inputs_of(data);
	slice_image_summer<double, spectrum_weight> summer(
		plan, spectrum_weight::parameters_type()
	);
	const auto offsets = offsets_at(0);
	summed_slice<double> sum(n);
	sum_slice(summer, offsets, inputs, sum);

	summer.start(make_span(offsets), inputs, sum);

	summed_slice<double> expected(n);
	expected.add_shells(data.get_radial().data(), 1);
	CHECK( identical_sums(sum, expected) );
	CHECK(
		std::vector<double>(sum.get_shells(), sum.get_shells() + h) ==
		std::vector<double>{ 1, 0, 1, 0 }
	);
	CHECK( sum.get_last_shell() == 2 );
}

TEST_CASE(
	"slice_image_summer should add the rows of a sum from several summers "
	"with the bits of one",
	"[slice_image_summer]"
)
{
	const auto n = GENERATE(std::size_t(6), std::size_t(7));
	const auto data = make_hypothesis_table<double>(
		insertion_variant::weighted, n, 2 * n, 29
	);
	const auto plan = plan_of(data);
	const auto inputs = inputs_of(data);
	const spectrum_weight::parameters_type parameters;
	const auto offsets = offsets_at(2);
	slice_image_summer<double, spectrum_weight> first(plan, parameters);
	summed_slice<double> expected(n);
	sum_slice(first, offsets, inputs, expected);

	slice_image_summer<double, spectrum_weight> second(plan, parameters);
	slice_image_summer<double, spectrum_weight> third(plan, parameters);
	summed_slice<double> sum(n);
	first.start(make_span(offsets), inputs, sum);
	third.add_rows(make_span(offsets), inputs, 5, n, sum);
	first.add_rows(make_span(offsets), inputs, 0, 2, sum);
	second.add_rows(make_span(offsets), inputs, 2, 5, sum);

	CHECK( identical_sums(sum, expected) );
}

TEST_CASE(
	"slice_image_summer should add nothing to the rows it is not given",
	"[slice_image_summer]"
)
{
	const std::size_t n = 6;
	const std::size_t h = n / 2 + 1;
	const auto data = make_hypothesis_table<double>(
		insertion_variant::weighted, n, 12, 31
	);
	const auto plan = plan_of(data);
	const auto inputs = inputs_of(data);
	slice_image_summer<double, spectrum_weight> summer(
		plan, spectrum_weight::parameters_type()
	);
	const auto offsets = offsets_at(1);
	summed_slice<double> expected(n);
	sum_slice(summer, offsets, inputs, expected);
	std::fill_n(expected.get_numerator(), 2 * h, std::complex<double>());
	std::fill_n(expected.get_denominator(), 2 * h, 0.0);

	summed_slice<double> sum(n);
	summer.start(make_span(offsets), inputs, sum);
	summer.add_rows(make_span(offsets), inputs, 2, n, sum);

	CHECK( identical_sums(sum, expected) );
}

TEST_CASE(
	"slice_image_summer should leave the sum empty when no image has a "
	"shell to add",
	"[slice_image_summer]"
)
{
	const std::size_t n = 6;
	auto data = make_hypothesis_table<double>(
		insertion_variant::weighted, n, 12, 17
	);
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
	sum_slice(summer, offsets, inputs, sum);

	CHECK( identical_sums(sum, summed_slice<double>(n)) );
}
