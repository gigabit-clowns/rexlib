// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_match_kernel.hpp>

#include <backends/cpu/em/skeletons/central_slice/slice_match_chunk.hpp>

#include <rexlib/core/span.hpp>

#include "fixtures/slice_kernel_cases.hpp"

#include <cstddef>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using namespace rexlib::test;
using Catch::Matchers::WithinAbs;

namespace
{

const double untouched = -77.0;

/**
 * @brief Match the slice of a case against its image.
 *
 * @return std::vector<double> The power, the cross term of each of the
 * selected shifts, and an element the kernel must leave untouched.
 */
template <typename T>
std::vector<double> run_match(
	const slice_kernel_case &operands,
	const placed_slice_image<T> &placed,
	const std::vector<std::size_t> &selected
)
{
	const auto n = operands.get_extent();
	const auto values = to_complex_samples<T>(operands.get_slice());
	const auto gains = to_real_values<T>(operands.get_transfer());
	const auto radial = to_real_values<T>(operands.get_radial());

	slice_match_weights<T> sample_weights(n);
	sample_weights.set_radial_weights(radial.data(), 1);

	const auto &moves = operands.get_shifts();
	shift_phases<T> factors(n);
	factors.resize(moves.size());
	for (std::size_t i = 0; i < moves.size(); ++i)
	{
		factors.set_shift(i, moves[i][0], moves[i][1]);
	}

	slice_match_kernel<T> matcher(n, placed.get_core());
	std::vector<double> result(selected.size() + 2, untouched);
	result[0] = matcher.match(
		values.data(),
		placed.get_first(),
		gains.data(),
		sample_weights,
		factors,
		make_span(selected),
		result.data() + 1
	);
	return result;
}

template <typename T>
std::vector<double> run_match(
	const slice_kernel_case &operands,
	const std::vector<std::size_t> &selected
)
{
	return run_match<T>(
		operands, placed_slice_image<T>(operands, 1, 1), selected
	);
}

} // anonymous namespace

TEST_CASE(
	"slice_match_kernel should give the power and the cross term of each "
	"shift",
	"[slice_match_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 1, 2, 7, 8, 12, 33);
	const slice_kernel_case operands(n, make_rising_radial(n), 21);

	const auto result = run_match<double>(operands, { 0, 1, 2 });

	CHECK_THAT( result[0], WithinAbs(operands.get_reference_power(), 1e-11) );
	for (std::size_t shift = 0; shift < 3; ++shift)
	{
		CHECK_THAT(
			result[1 + shift],
			WithinAbs(operands.get_reference_cross(shift), 1e-11)
		);
	}
	CHECK( result[4] == untouched );
}

TEST_CASE(
	"slice_match_kernel should match rows wider than the chunk it weighs "
	"at a time",
	"[slice_match_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 140, 141, 270);
	REQUIRE( n / 2 > slice_match_chunk<double>::size );
	const slice_kernel_case operands(n, make_rising_radial(n), 27);

	const auto result = run_match<double>(operands, { 2, 0 });

	CHECK_THAT( result[0], WithinAbs(operands.get_reference_power(), 1e-8) );
	CHECK_THAT( result[1], WithinAbs(operands.get_reference_cross(2), 1e-8) );
	CHECK_THAT( result[2], WithinAbs(operands.get_reference_cross(0), 1e-8) );
}

TEST_CASE(
	"slice_match_kernel should match in single precision",
	"[slice_match_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8, 33);
	const slice_kernel_case operands(n, make_rising_radial(n), 34);

	const auto result = run_match<float>(operands, { 0, 1, 2 });

	CHECK_THAT( result[0], WithinAbs(operands.get_reference_power(), 2e-3) );
	for (std::size_t shift = 0; shift < 3; ++shift)
	{
		CHECK_THAT(
			result[1 + shift],
			WithinAbs(operands.get_reference_cross(shift), 2e-3)
		);
	}
}

TEST_CASE(
	"slice_match_kernel should read no sample past the last shell with a "
	"weight, and multiply by a weight of 0 before it",
	"[slice_match_kernel]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 9, 10);
	std::vector<double> radial(n / 2 + 1, 0.0);
	radial[0] = 1.5;
	radial[2] = 0.75;
	radial[3] = 2.0;
	slice_kernel_case operands(n, radial, 5);
	operands.poison_unmatched();

	const auto result = run_match<double>(operands, { 0, 1, 2 });

	CHECK_THAT( result[0], WithinAbs(operands.get_reference_power(), 1e-11) );
	for (std::size_t shift = 0; shift < 3; ++shift)
	{
		CHECK_THAT(
			result[1 + shift],
			WithinAbs(operands.get_reference_cross(shift), 1e-11)
		);
	}
}

TEST_CASE(
	"slice_match_kernel should give an image that is not contiguous the "
	"bits of the contiguous one",
	"[slice_match_kernel]"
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

	const auto result = run_match<float>(
		operands,
		placed_slice_image<float>(operands, row_step, column_step),
		selected
	);

	CHECK( result == run_match<float>(operands, selected) );
}

TEST_CASE(
	"slice_match_kernel should match under the listed shifts alone, in "
	"their order",
	"[slice_match_kernel]"
)
{
	const slice_kernel_case operands(8, make_rising_radial(8), 13);
	const auto all = run_match<double>(operands, { 0, 1, 2 });

	const auto result = run_match<double>(operands, { 2, 0 });

	CHECK( result[0] == all[0] );
	CHECK( result[1] == all[3] );
	CHECK( result[2] == all[1] );
	CHECK( result[3] == untouched );
}

TEST_CASE(
	"slice_match_kernel should give the power when no shift is listed",
	"[slice_match_kernel]"
)
{
	const slice_kernel_case operands(7, make_rising_radial(7), 13);
	const auto all = run_match<double>(operands, { 0, 1, 2 });

	const auto result = run_match<double>(operands, {});

	CHECK( result[0] == all[0] );
	CHECK( result[1] == untouched );
}

TEST_CASE(
	"slice_match_kernel should give sums of 0 when every radial weight is 0",
	"[slice_match_kernel]"
)
{
	slice_kernel_case operands(8, std::vector<double>(5, 0.0), 3);
	operands.poison_unmatched();

	const auto result = run_match<double>(operands, { 1, 2 });

	CHECK( result[0] == 0.0 );
	CHECK( result[1] == 0.0 );
	CHECK( result[2] == 0.0 );
}
