// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <backends/cpu/em/programs/spectrum/translate_half_spectrum_2d/translate_half_spectrum_2d_map_kernel.hpp> // editorconfig-checker-disable-line

#include <backends/cpu/loops/strides/inner_loop_stride_dispatch.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <boost/math/constants/constants.hpp>

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <tuple>
#include <vector>

using namespace rexlib::cpu;

namespace
{

const double shift_along_x = 1.25;
const double shift_along_y = -0.5;

template <typename T>
const T* as_input(const std::vector<T> &values)
{
	return values.data();
}

std::complex<double> value_at(std::size_t row, std::size_t column)
{
	return std::complex<double>(
		1.0 + static_cast<double>(row * 10 + column),
		0.5 - static_cast<double>(row + column * 10)
	);
}

/**
 * @brief The frequency of a row of the half spectrum of an image of extent
 * by extent pixels.
 */
double row_frequency(std::size_t row, std::size_t extent)
{
	return row < (extent + 1) / 2
		? static_cast<double>(row)
		: static_cast<double>(row) - static_cast<double>(extent);
}

std::complex<double> expected_at(
	std::size_t row,
	std::size_t column,
	std::size_t extent
)
{
	using boost::math::double_constants::pi;

	const auto k_x = static_cast<double>(column);
	const auto k_y = row_frequency(row, extent);
	const auto angle =
		-2.0 * pi * (k_x * shift_along_x + k_y * shift_along_y) /
		static_cast<double>(extent);
	return value_at(row, column) * std::polar(1.0, angle);
}

} // anonymous namespace

TEST_CASE(
	"translate_half_spectrum_2d_map_kernel should multiply a run along any "
	"axis by the phase of its elements",
	"[translate_half_spectrum_2d_map_kernel]"
)
{
	const auto extent = GENERATE(as<std::size_t>(), 8, 7);
	const auto inner_axis = GENERATE(as<std::size_t>(), 0, 1);
	const std::array<std::size_t, 2> extents = {{ extent, extent / 2 + 1 }};
	const translate_half_spectrum_2d_map_kernel<double> kernel(
		resolve_run_function<double>(sincos_elementary_function()),
		extent,
		shift_along_x,
		shift_along_y
	);
	std::array<std::ptrdiff_t, 2> position = {{ 5, 3 }};
	position[inner_axis] = 0;

	const auto count = extents[inner_axis];
	std::vector<std::complex<double>> spectrum(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		std::array<std::size_t, 2> at = {{ 5, 3 }};
		at[inner_axis] = i;
		spectrum[i] = value_at(at[0], at[1]);
	}

	std::vector<std::complex<double>> results(count, -1.0);
	kernel(
		std::make_tuple(results.data(), as_input(spectrum)),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		count,
		multidimensional_index(2, inner_axis).rebased(position.data())
	);

	for (std::size_t i = 0; i < count; ++i)
	{
		std::array<std::size_t, 2> at = {{ 5, 3 }};
		at[inner_axis] = i;
		INFO( "extent " << extent << ", element " << at[0] << ", " << at[1] );
		CHECK(
			std::abs(results[i] - expected_at(at[0], at[1], extent)) < 1e-12
		);
	}
}

TEST_CASE(
	"translate_half_spectrum_2d_map_kernel should start a run at any "
	"element",
	"[translate_half_spectrum_2d_map_kernel]"
)
{
	const std::size_t extent = 8;
	const translate_half_spectrum_2d_map_kernel<double> kernel(
		resolve_run_function<double>(sincos_elementary_function()),
		extent,
		shift_along_x,
		shift_along_y
	);
	const std::array<std::ptrdiff_t, 2> position = {{ 6, 2 }};
	const std::vector<std::complex<double>> spectrum = {
		value_at(6, 2), value_at(6, 3), value_at(6, 4)
	};

	std::vector<std::complex<double>> results(3, -1.0);
	kernel(
		std::make_tuple(results.data(), as_input(spectrum)),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		results.size(),
		multidimensional_index(2, 1).rebased(position.data())
	);

	for (std::size_t i = 0; i < 3; ++i)
	{
		CHECK( std::abs(results[i] - expected_at(6, 2 + i, extent)) < 1e-12 );
	}
}

TEST_CASE(
	"translate_half_spectrum_2d_map_kernel should translate a single "
	"element of a traversal without axes",
	"[translate_half_spectrum_2d_map_kernel]"
)
{
	const std::size_t extent = 8;
	const translate_half_spectrum_2d_map_kernel<double> kernel(
		resolve_run_function<double>(sincos_elementary_function()),
		extent,
		shift_along_x,
		shift_along_y
	);
	const std::array<std::ptrdiff_t, 2> position = {{ 3, 4 }};
	const auto value = value_at(3, 4);

	std::complex<double> result = -1.0;
	kernel(
		std::make_tuple(&result, &value),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		1,
		multidimensional_index(2, 2).rebased(position.data())
	);

	CHECK( std::abs(result - expected_at(3, 4, extent)) < 1e-12 );
}

TEST_CASE(
	"translate_half_spectrum_2d_map_kernel should read and write strided "
	"runs",
	"[translate_half_spectrum_2d_map_kernel]"
)
{
	const std::size_t extent = 8;
	const translate_half_spectrum_2d_map_kernel<float> kernel(
		resolve_run_function<double>(sincos_elementary_function()),
		extent,
		shift_along_x,
		shift_along_y
	);
	const std::array<std::ptrdiff_t, 2> position = {{ 1, 0 }};
	std::vector<std::complex<float>> spectrum(15, -9.0F);
	for (std::size_t column = 0; column < 5; ++column)
	{
		spectrum[3 * column] = std::complex<float>(value_at(1, column));
	}

	std::vector<std::complex<float>> results(10, -1.0F);
	kernel(
		std::make_tuple(results.data(), as_input(spectrum)),
		std::make_tuple(std::ptrdiff_t(2), std::ptrdiff_t(3)),
		5,
		multidimensional_index(2, 1).rebased(position.data())
	);

	for (std::size_t column = 0; column < 5; ++column)
	{
		const auto result = std::complex<double>(results[2 * column]);
		CHECK( std::abs(result - expected_at(1, column, extent)) < 1e-4 );
		CHECK( results[2 * column + 1] == std::complex<float>(-1.0F) );
	}
}

TEST_CASE(
	"translate_half_spectrum_2d_map_kernel should give the row n / 2 of an "
	"even extent the frequency -n / 2",
	"[translate_half_spectrum_2d_map_kernel]"
)
{
	const std::size_t extent = 8;
	const translate_half_spectrum_2d_map_kernel<double> kernel(
		resolve_run_function<double>(sincos_elementary_function()),
		extent,
		0.0,
		0.5
	);
	const std::array<std::ptrdiff_t, 2> position = {{ 4, 0 }};
	const std::complex<double> value = 1.0;

	std::complex<double> result = -1.0;
	kernel(
		std::make_tuple(&result, &value),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		1,
		multidimensional_index(2, 1).rebased(position.data())
	);

	CHECK( std::abs(result - std::complex<double>(0.0, 1.0)) < 1e-12 );
}

TEST_CASE(
	"translate_half_spectrum_2d_map_kernel should leave the spectrum as it "
	"is for a shift of 0",
	"[translate_half_spectrum_2d_map_kernel]"
)
{
	const std::size_t extent = 7;
	const translate_half_spectrum_2d_map_kernel<float> kernel(
		resolve_run_function<double>(sincos_elementary_function()),
		extent,
		0.0,
		0.0
	);
	const std::array<std::ptrdiff_t, 2> position = {{ 5, 0 }};
	std::vector<std::complex<float>> spectrum(4);
	for (std::size_t column = 0; column < 4; ++column)
	{
		spectrum[column] = std::complex<float>(value_at(5, column));
	}

	std::vector<std::complex<float>> results(4, -1.0F);
	kernel(
		std::make_tuple(results.data(), as_input(spectrum)),
		std::make_tuple(contiguous_stride_tag(), contiguous_stride_tag()),
		results.size(),
		multidimensional_index(2, 1).rebased(position.data())
	);

	CHECK( results == spectrum );
}
