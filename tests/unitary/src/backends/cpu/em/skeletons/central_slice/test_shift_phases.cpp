// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>

#include <backends/cpu/skeletons/fourier/axis_phase.hpp>

#include <rexlib/core/span.hpp>

#include <boost/math/constants/constants.hpp>

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib;
using namespace rexlib::cpu;
using Catch::Matchers::WithinAbs;

namespace
{

/**
 * @brief A run of three shifts of a slice of some extent.
 */
template <typename T>
shift_phases<T> make_three_shifts(std::size_t extent)
{
	shift_phases<T> result(extent);
	result.resize(3);
	result.set_shift(0, 0.0, 0.0);
	result.set_shift(1, 1.25, -0.75);
	result.set_shift(2, -3.5, 2.0);
	return result;
}

/**
 * @brief The factor of a shift of a run at a sample.
 */
std::complex<double> factor_at(
	const shift_phases<double> &run,
	std::size_t shift,
	std::size_t row,
	std::size_t column
)
{
	const std::complex<double> along_x(
		run.get_x_real(shift)[column],
		run.get_x_imaginary(shift)[column]
	);
	const std::complex<double> along_y(
		run.get_y_real(shift)[row],
		run.get_y_imaginary(shift)[row]
	);
	return along_x * along_y;
}

} // anonymous namespace

TEST_CASE(
	"shift_phases should start as an empty run and hold the number of "
	"shifts it is resized to",
	"[shift_phases]"
)
{
	shift_phases<double> run(8);

	CHECK( run.get_count() == 0 );

	run.resize(3);

	CHECK( run.get_count() == 3 );
}

TEST_CASE(
	"shift_phases should hold the factors fill_axis_phase gives each axis "
	"of each shift",
	"[shift_phases]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto h = n / 2 + 1;
	const std::vector<double> xs = { 0.0, 1.25, -3.5 };
	const std::vector<double> ys = { 0.0, -0.75, 2.0 };

	shift_phases<double> run(n);
	run.resize(xs.size());
	for (std::size_t index = 0; index < xs.size(); ++index)
	{
		run.set_shift(index, xs[index], ys[index]);
	}

	for (std::size_t index = 0; index < xs.size(); ++index)
	{
		std::vector<std::complex<double>> along_x(h);
		std::vector<std::complex<double>> along_y(n);
		const auto sincos =
			resolve_run_function<double>(sincos_elementary_function());
		fill_axis_phase(sincos, along_x.data(), h, n, xs[index]);
		fill_axis_phase(sincos, along_y.data(), n, n, ys[index]);

		for (std::size_t j = 0; j < h; ++j)
		{
			CHECK( run.get_x_real(index)[j] == along_x[j].real() );
			CHECK( run.get_x_imaginary(index)[j] == along_x[j].imag() );
		}
		for (std::size_t j = 0; j < n; ++j)
		{
			CHECK( run.get_y_real(index)[j] == along_y[j].real() );
			CHECK( run.get_y_imaginary(index)[j] == along_y[j].imag() );
		}
	}
}

TEST_CASE(
	"shift_phases should advance the phase of a frequency by the shift "
	"times the frequency over the extent",
	"[shift_phases]"
)
{
	using boost::math::double_constants::pi;

	shift_phases<double> run(8);
	run.resize(1);
	run.set_shift(0, 2.0, 1.0);

	const auto eighth_real = std::cos(pi / 4);
	const auto eighth_imaginary = std::sin(pi / 4);
	CHECK_THAT( run.get_x_real(0)[1], WithinAbs(0.0, 1e-15) );
	CHECK_THAT( run.get_x_imaginary(0)[1], WithinAbs(1.0, 1e-15) );
	CHECK_THAT( run.get_y_real(0)[1], WithinAbs(eighth_real, 1e-15) );
	CHECK_THAT( run.get_y_imaginary(0)[1], WithinAbs(eighth_imaginary, 1e-15) );
	CHECK_THAT( run.get_y_real(0)[7], WithinAbs(eighth_real, 1e-15) );
	CHECK_THAT(
		run.get_y_imaginary(0)[7],
		WithinAbs(-eighth_imaginary, 1e-15)
	);
}

TEST_CASE(
	"shift_phases should replace a shift without changing the others",
	"[shift_phases]"
)
{
	shift_phases<float> run(7);
	run.resize(2);
	run.set_shift(0, 1.5, -2.0);
	run.set_shift(1, 0.25, 0.5);

	shift_phases<float> expected(7);
	expected.resize(2);
	expected.set_shift(0, 1.5, -2.0);
	expected.set_shift(1, -1.0, 3.0);

	run.set_shift(1, -1.0, 3.0);

	for (std::size_t index = 0; index < 2; ++index)
	{
		for (std::size_t j = 0; j < 4; ++j)
		{
			CHECK( run.get_x_real(index)[j] == expected.get_x_real(index)[j] );
			CHECK(
				run.get_x_imaginary(index)[j] ==
				expected.get_x_imaginary(index)[j]
			);
		}
		for (std::size_t j = 0; j < 7; ++j)
		{
			CHECK( run.get_y_real(index)[j] == expected.get_y_real(index)[j] );
			CHECK(
				run.get_y_imaginary(index)[j] ==
				expected.get_y_imaginary(index)[j]
			);
		}
	}
}

TEST_CASE(
	"shift_phases should sum the weighted factors of the shifts it is given "
	"over a run of samples of a row",
	"[shift_phases]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto h = n / 2 + 1;
	const auto run = make_three_shifts<double>(n);
	const std::array<std::size_t, 2> shifts = {{ 2, 1 }};
	const std::array<double, 2> weights = {{ 0.75, -1.5 }};
	const std::size_t row = n - 2;
	const std::size_t first_column = 1;
	const auto sample_count = h - first_column;
	std::vector<double> real(sample_count + 1, 55.0);
	std::vector<double> imaginary(sample_count + 1, 55.0);

	run.sum_factors(
		make_span(shifts),
		make_span(weights),
		row,
		first_column,
		sample_count,
		real.data(),
		imaginary.data()
	);

	for (std::size_t sample = 0; sample < sample_count; ++sample)
	{
		const auto column = first_column + sample;
		const auto expected =
			weights[0] * factor_at(run, 2, row, column) +
			weights[1] * factor_at(run, 1, row, column);
		CHECK_THAT( real[sample], WithinAbs(expected.real(), 1e-15) );
		CHECK_THAT( imaginary[sample], WithinAbs(expected.imag(), 1e-15) );
	}
	CHECK( real[sample_count] == 55.0 );
	CHECK( imaginary[sample_count] == 55.0 );
}

TEST_CASE(
	"shift_phases should give a sum of 0 to the factors of no shift",
	"[shift_phases]"
)
{
	const auto run = make_three_shifts<float>(8);
	std::vector<float> real(5, 55.0f);
	std::vector<float> imaginary(5, 55.0f);

	run.sum_factors(
		span<const std::size_t>(),
		span<const float>(),
		3,
		0,
		5,
		real.data(),
		imaginary.data()
	);

	CHECK( real == std::vector<float>(5, 0.0f) );
	CHECK( imaginary == std::vector<float>(5, 0.0f) );
}

TEST_CASE(
	"shift_phases should give the factors of a shift as the sum of that "
	"shift under a weight of 1",
	"[shift_phases]"
)
{
	const auto run = make_three_shifts<double>(7);
	const std::array<std::size_t, 1> shifts = {{ 1 }};
	const std::array<double, 1> weights = {{ 1.0 }};
	std::vector<double> real(4);
	std::vector<double> imaginary(4);

	run.sum_factors(
		make_span(shifts),
		make_span(weights),
		5,
		0,
		4,
		real.data(),
		imaginary.data()
	);

	for (std::size_t column = 0; column < 4; ++column)
	{
		const auto expected = factor_at(run, 1, 5, column);
		CHECK_THAT( real[column], WithinAbs(expected.real(), 1e-15) );
		CHECK_THAT( imaginary[column], WithinAbs(expected.imag(), 1e-15) );
	}
}
