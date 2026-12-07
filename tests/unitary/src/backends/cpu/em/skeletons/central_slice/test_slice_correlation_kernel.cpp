// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_correlation_kernel.hpp>

#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_match_chunk.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_match_kernel.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_match_weights.hpp>

#include <rexlib/core/span.hpp>

#include "fixtures/slice_correlation_cases.hpp"
#include "fixtures/slice_kernel_cases.hpp"

#include <cmath>
#include <cstddef>
#include <limits>
#include <tuple>
#include <utility>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;
using Catch::Matchers::WithinAbs;

namespace
{

/**
 * @brief The cross sums and the power sums of the shells.
 */
using shell_sums = std::pair<std::vector<double>, std::vector<double>>;

const double start_value = 5.0;

/**
 * @brief Correlate the slice of a case with its image, adding to sums.
 *
 * @param correlator The kernel.
 * @param operands The case.
 * @param placed The image of the case, as it is stored.
 * @param selected The shifts of the case to correlate under.
 * @param selected_weights The weight of each of those shifts.
 * @param sums The sums to add to.
 */
template <typename T>
void correlate_case(
	slice_correlation_kernel<T> &correlator,
	const slice_kernel_case &operands,
	const placed_slice_image<T> &placed,
	const std::vector<std::size_t> &selected,
	const std::vector<double> &selected_weights,
	shell_sums &sums
)
{
	const auto n = operands.get_extent();
	const auto values = to_complex_samples<T>(operands.get_slice());
	const auto gains = to_real_values<T>(operands.get_transfer());
	const auto radial = to_real_values<T>(operands.get_radial());
	const auto shares = to_real_values<T>(selected_weights);

	slice_match_weights<T> sample_weights(n);
	sample_weights.set_radial_weights(radial.data(), 1);

	const auto &moves = operands.get_shifts();
	shift_phases<T> factors(n);
	factors.resize(moves.size());
	for (std::size_t i = 0; i < moves.size(); ++i)
	{
		factors.set_shift(i, moves[i][0], moves[i][1]);
	}

	correlator.correlate(
		values.data(),
		placed.get_first(),
		gains.data(),
		sample_weights,
		factors,
		make_span(selected),
		make_span(shares),
		sums.first.data(),
		sums.second.data()
	);
}

/**
 * @brief Correlate the slice of a case with its image, as it is stored,
 * with a new kernel.
 *
 * @return shell_sums The sums, which start at the start value.
 */
template <typename T>
shell_sums run_correlation(
	const slice_kernel_case &operands,
	const placed_slice_image<T> &placed,
	const std::vector<std::size_t> &selected,
	const std::vector<double> &selected_weights
)
{
	const auto h = operands.get_extent() / 2 + 1;
	shell_sums result(
		std::vector<double>(h, start_value),
		std::vector<double>(h, start_value)
	);
	slice_correlation_kernel<T> correlator(
		operands.get_extent(), placed.get_core()
	);
	correlate_case(
		correlator, operands, placed, selected, selected_weights, result
	);
	return result;
}

template <typename T>
shell_sums run_correlation(
	const slice_kernel_case &operands,
	const std::vector<std::size_t> &selected,
	const std::vector<double> &selected_weights
)
{
	return run_correlation<T>(
		operands,
		placed_slice_image<T>(operands, 1, 1),
		selected,
		selected_weights
	);
}

/**
 * @brief The sums the contract states for some shifts of a case, added
 * to the start value.
 */
shell_sums reference_sums(
	const slice_kernel_case &operands,
	const std::vector<std::size_t> &selected,
	const std::vector<double> &selected_weights
)
{
	kernel_shift_list moves;
	double total = 0.0;
	for (std::size_t i = 0; i < selected.size(); ++i)
	{
		moves.push_back(operands.get_shifts()[selected[i]]);
		total += selected_weights[i];
	}

	shell_sums result(
		reference_shell_cross(
			operands.get_extent(),
			operands.get_slice(),
			operands.get_image(),
			operands.get_transfer(),
			operands.get_radial(),
			moves,
			selected_weights
		),
		reference_shell_power(
			operands.get_extent(),
			operands.get_slice(),
			operands.get_transfer(),
			operands.get_radial(),
			total
		)
	);
	for (std::size_t shell = 0; shell < result.first.size(); ++shell)
	{
		result.first[shell] += start_value;
		result.second[shell] += start_value;
	}
	return result;
}

void check_sums_close(
	const shell_sums &result,
	const shell_sums &expected,
	double tolerance
)
{
	REQUIRE( result.first.size() == expected.first.size() );
	REQUIRE( result.second.size() == expected.second.size() );
	for (std::size_t shell = 0; shell < expected.first.size(); ++shell)
	{
		CAPTURE( shell );
		CHECK_THAT(
			result.first[shell],
			WithinAbs(expected.first[shell], tolerance)
		);
		CHECK_THAT(
			result.second[shell],
			WithinAbs(expected.second[shell], tolerance)
		);
	}
}

} // anonymous namespace

TEST_CASE(
	"slice_correlation_kernel should add the cross sum and the power sum "
	"of every shell",
	"[slice_correlation_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 1, 2, 7, 8, 12, 33);
	const slice_kernel_case operands(n, make_rising_radial(n), 21);
	const std::vector<std::size_t> selected = { 2, 0, 1 };
	const std::vector<double> selected_weights = { 0.75, -1.5, 0.25 };

	const auto result =
		run_correlation<double>(operands, selected, selected_weights);

	check_sums_close(
		result,
		reference_sums(operands, selected, selected_weights),
		1e-11
	);
}

TEST_CASE(
	"slice_correlation_kernel should give sums whose 2 cross - power, "
	"added over the shells, is what slice_match_kernel gives a shift",
	"[slice_correlation_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8, 33);
	const std::vector<std::size_t> selected = { 1 };
	const slice_kernel_case operands(n, make_rising_radial(n), 22);
	const placed_slice_image<double> placed(operands, 1, 1);
	const auto values = to_complex_samples<double>(operands.get_slice());
	slice_match_weights<double> sample_weights(n);
	sample_weights.set_radial_weights(operands.get_radial().data(), 1);
	shift_phases<double> factors(n);
	factors.resize(3);
	for (std::size_t i = 0; i < 3; ++i)
	{
		factors.set_shift(
			i, operands.get_shifts()[i][0], operands.get_shifts()[i][1]
		);
	}
	slice_match_kernel<double> matcher(n, placed.get_core());
	double matched_cross = 0.0;
	const auto matched_power = matcher.match(
		values.data(),
		placed.get_first(),
		operands.get_transfer().data(),
		sample_weights,
		factors,
		make_span(selected),
		&matched_cross
	);

	const auto result = run_correlation<double>(operands, selected, { 1.0 });

	double score = 0.0;
	for (std::size_t shell = 0; shell < n / 2 + 1; ++shell)
	{
		score +=
			2.0 * (result.first[shell] - start_value) -
			(result.second[shell] - start_value);
	}
	CHECK_THAT(
		score,
		WithinAbs(2.0 * matched_cross - matched_power, 1e-11)
	);
}

TEST_CASE(
	"slice_correlation_kernel should correlate rows wider than the chunk "
	"it weighs at a time",
	"[slice_correlation_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 140, 141);
	REQUIRE( n / 2 > slice_match_chunk<double>::size );
	const slice_kernel_case operands(n, make_rising_radial(n), 27);
	const std::vector<std::size_t> selected = { 1, 2 };
	const std::vector<double> selected_weights = { 0.5, 2.0 };

	const auto result =
		run_correlation<double>(operands, selected, selected_weights);

	check_sums_close(
		result,
		reference_sums(operands, selected, selected_weights),
		1e-8
	);
}

TEST_CASE(
	"slice_correlation_kernel should correlate in single precision",
	"[slice_correlation_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8, 33);
	const slice_kernel_case operands(n, make_rising_radial(n), 34);
	const std::vector<std::size_t> selected = { 0, 1, 2 };
	const std::vector<double> selected_weights = { 1.0, 0.5, 0.25 };

	const auto result =
		run_correlation<float>(operands, selected, selected_weights);

	check_sums_close(
		result,
		reference_sums(operands, selected, selected_weights),
		2e-3
	);
}

TEST_CASE(
	"slice_correlation_kernel should read no sample past the last shell "
	"with a weight, leave the shells past it as they are, and multiply by "
	"a weight of 0 before it",
	"[slice_correlation_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 9, 10);
	std::vector<double> radial(n / 2 + 1, 0.0);
	radial[0] = 1.5;
	radial[2] = 0.75;
	radial[3] = 2.0;
	slice_kernel_case operands(n, radial, 5);
	operands.poison_unmatched();
	const std::vector<std::size_t> selected = { 0, 1, 2 };
	const std::vector<double> selected_weights = { 1.0, 0.5, 0.25 };

	const auto result =
		run_correlation<double>(operands, selected, selected_weights);

	check_sums_close(
		result,
		reference_sums(operands, selected, selected_weights),
		1e-11
	);
	CHECK( result.first[1] == start_value );
	CHECK( result.second[1] == start_value );
	for (std::size_t shell = 4; shell < n / 2 + 1; ++shell)
	{
		CHECK( result.first[shell] == start_value );
		CHECK( result.second[shell] == start_value );
	}
}

TEST_CASE(
	"slice_correlation_kernel should give an image that is not contiguous "
	"the bits of the contiguous one",
	"[slice_correlation_kernel]"
)
{
	std::ptrdiff_t row_step = 0;
	std::ptrdiff_t column_step = 0;
	std::tie(row_step, column_step) = GENERATE(
		table<std::ptrdiff_t, std::ptrdiff_t>({
			{ 2, 1 },
			{ 1, 2 },
			{ -1, 1 },
			{ 1, -1 },
			{ -2, -3 }
		})
	);
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const slice_kernel_case operands(n, make_rising_radial(n), 8);
	const std::vector<std::size_t> selected = { 0, 1, 2 };
	const std::vector<double> selected_weights = { 1.0, 0.5, 0.25 };

	const auto result = run_correlation<float>(
		operands,
		placed_slice_image<float>(operands, row_step, column_step),
		selected,
		selected_weights
	);

	CHECK(
		result ==
		run_correlation<float>(operands, selected, selected_weights)
	);
}

TEST_CASE(
	"slice_correlation_kernel should scale the power sums by the sum of "
	"the weights of the shifts",
	"[slice_correlation_kernel]"
)
{
	const slice_kernel_case operands(8, make_rising_radial(8), 13);
	const auto unit = run_correlation<double>(operands, { 1 }, { 1.0 });

	const auto result = run_correlation<double>(
		operands, { 0, 1, 2 }, { 0.5, 0.25, 1.0 }
	);

	for (std::size_t shell = 0; shell < 5; ++shell)
	{
		CAPTURE( shell );
		CHECK_THAT(
			result.second[shell] - start_value,
			WithinAbs(1.75 * (unit.second[shell] - start_value), 1e-12)
		);
	}
}

TEST_CASE(
	"slice_correlation_kernel should multiply by the weight of a shift "
	"whatever its sign",
	"[slice_correlation_kernel]"
)
{
	const slice_kernel_case operands(7, make_rising_radial(7), 14);
	const auto unit = run_correlation<double>(operands, { 2 }, { 1.0 });

	const auto result = run_correlation<double>(operands, { 2 }, { -2.0 });

	for (std::size_t shell = 0; shell < 4; ++shell)
	{
		CAPTURE( shell );
		CHECK_THAT(
			result.first[shell] - start_value,
			WithinAbs(-2.0 * (unit.first[shell] - start_value), 1e-12)
		);
		CHECK_THAT(
			result.second[shell] - start_value,
			WithinAbs(-2.0 * (unit.second[shell] - start_value), 1e-12)
		);
	}
}

TEST_CASE(
	"slice_correlation_kernel should give sums that are not a number to "
	"a shift whose weight is not a number",
	"[slice_correlation_kernel]"
)
{
	const auto not_a_number = std::numeric_limits<double>::quiet_NaN();
	const slice_kernel_case operands(7, make_rising_radial(7), 15);

	const auto result =
		run_correlation<double>(operands, { 0, 1 }, { 1.0, not_a_number });

	for (std::size_t shell = 0; shell < 4; ++shell)
	{
		CAPTURE( shell );
		CHECK( std::isnan(result.first[shell]) );
		CHECK( std::isnan(result.second[shell]) );
	}
}

TEST_CASE(
	"slice_correlation_kernel should read nothing and add nothing when no "
	"shift is listed",
	"[slice_correlation_kernel]"
)
{
	slice_kernel_case operands(8, std::vector<double>(5, 0.0), 3);
	operands.poison_unmatched();
	const auto weighted_radial = make_rising_radial(8);
	const placed_slice_image<double> placed(operands, 1, 1);
	shell_sums result(
		std::vector<double>(5, start_value),
		std::vector<double>(5, start_value)
	);
	slice_correlation_kernel<double> correlator(8, placed.get_core());

	// Every sample is not a number, and the match weights cover a disc.
	const auto values = to_complex_samples<double>(operands.get_slice());
	slice_match_weights<double> sample_weights(8);
	sample_weights.set_radial_weights(weighted_radial.data(), 1);
	shift_phases<double> factors(8);
	correlator.correlate(
		values.data(),
		placed.get_first(),
		operands.get_transfer().data(),
		sample_weights,
		factors,
		span<const std::size_t>(),
		span<const double>(),
		result.first.data(),
		result.second.data()
	);

	CHECK( result.first == std::vector<double>(5, start_value) );
	CHECK( result.second == std::vector<double>(5, start_value) );
}

TEST_CASE(
	"slice_correlation_kernel should add nothing when every radial weight "
	"is 0",
	"[slice_correlation_kernel]"
)
{
	slice_kernel_case operands(8, std::vector<double>(5, 0.0), 3);
	operands.poison_unmatched();

	const auto result =
		run_correlation<double>(operands, { 1, 2 }, { 1.0, 1.0 });

	CHECK( result.first == std::vector<double>(5, start_value) );
	CHECK( result.second == std::vector<double>(5, start_value) );
}

TEST_CASE(
	"slice_correlation_kernel should give the same sums to a case "
	"whatever it correlated before",
	"[slice_correlation_kernel]"
)
{
	const slice_kernel_case earlier(8, make_rising_radial(8), 16);
	const slice_kernel_case operands(8, make_rising_radial(8), 17);
	const placed_slice_image<double> earlier_placed(earlier, 1, 1);
	const placed_slice_image<double> placed(operands, 1, 1);
	const std::vector<std::size_t> selected = { 0, 2 };
	const std::vector<double> selected_weights = { 0.5, 1.5 };
	const auto expected =
		run_correlation<double>(operands, selected, selected_weights);
	shell_sums scratch(
		std::vector<double>(5, start_value),
		std::vector<double>(5, start_value)
	);
	shell_sums result = scratch;
	slice_correlation_kernel<double> correlator(8, placed.get_core());

	correlate_case(
		correlator, earlier, earlier_placed, { 1 }, { 3.0 }, scratch
	);
	correlate_case(
		correlator, operands, placed, selected, selected_weights, result
	);

	CHECK( result == expected );
}
