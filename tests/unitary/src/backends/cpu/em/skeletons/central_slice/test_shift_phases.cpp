// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>

#include <backends/cpu/skeletons/fourier/axis_phase.hpp>

#include <boost/math/constants/constants.hpp>

#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

using namespace rexlib::cpu;
using Catch::Matchers::WithinAbs;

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
		fill_axis_phase(along_x.data(), h, n, xs[index]);
		fill_axis_phase(along_y.data(), n, n, ys[index]);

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
