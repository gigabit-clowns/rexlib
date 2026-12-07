// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/functional/spectrum.hpp>

#include "../../functional/fixtures/cpu_execution_context_fixture.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/numerical/fixed_width_float.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/fourier.hpp>
#include <rexlib/functional/view.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace rexlib;

namespace
{

using extent_list_type = std::vector<std::size_t>;
using complex_list_type = std::vector<std::complex<double>>;

std::size_t count_of(const extent_list_type &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

/**
 * @brief The extents of the half spectrum of a signal of n samples along
 * each of its axes.
 */
extent_list_type half_spectrum_extents(std::size_t rank, std::size_t n)
{
	extent_list_type extents(rank, n);
	extents.back() = n / 2 + 1;
	return extents;
}

/**
 * @brief The shell of the element at a row-major position of a half
 * spectrum of extent n.
 */
std::size_t shell_of(
	std::size_t position,
	const extent_list_type &extents,
	std::size_t n
)
{
	const auto column = static_cast<double>(position % extents.back());
	position /= extents.back();

	auto squared_radius = column * column;
	for (std::size_t axis = extents.size() - 1; axis-- > 0;)
	{
		const auto index = position % n;
		position /= n;
		const auto frequency = index < (n + 1) / 2
			? static_cast<double>(index)
			: static_cast<double>(index) - static_cast<double>(n);
		squared_radius += frequency * frequency;
	}

	return static_cast<std::size_t>(
		std::floor(std::sqrt(squared_radius) + 0.5)
	);
}

/**
 * @brief The mean of each shell of a half spectrum over the full spectrum
 * it stands for.
 */
std::vector<double> reference_average(
	const std::vector<double> &spectrum,
	const extent_list_type &extents,
	std::size_t n
)
{
	const auto shell_count = n / 2 + 1;
	std::vector<double> sums(shell_count);
	std::vector<double> counts(shell_count);
	for (std::size_t position = 0; position < spectrum.size(); ++position)
	{
		const auto shell = shell_of(position, extents, n);
		if (shell >= shell_count)
		{
			continue;
		}

		const auto column = position % extents.back();
		const bool own_opposite = column == 0 || 2 * column == n;
		const auto multiplicity = own_opposite ? 1.0 : 2.0;
		sums[shell] += multiplicity * spectrum[position];
		counts[shell] += multiplicity;
	}

	for (std::size_t shell = 0; shell < shell_count; ++shell)
	{
		sums[shell] /= counts[shell];
	}
	return sums;
}

std::vector<double> make_values(std::size_t count)
{
	std::vector<double> values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = 0.5 + static_cast<double>((i * 2654435761U) % 997) / 32.0;
	}
	return values;
}

complex_list_type make_complex_values(std::size_t count)
{
	const auto parts = make_values(2 * count);
	complex_list_type values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		values[i] = std::complex<double>(parts[2 * i], -parts[2 * i + 1]);
	}
	return values;
}

/**
 * @brief The frequency of an index along a full axis of n samples.
 */
double frequency_of(std::size_t index, std::size_t n)
{
	return index < (n + 1) / 2
		? static_cast<double>(index)
		: static_cast<double>(index) - static_cast<double>(n);
}

/**
 * @brief The half spectrum of an image of n by n pixels, moved by a shift.
 */
complex_list_type reference_translation(
	const complex_list_type &spectrum,
	std::size_t n,
	double shift_x,
	double shift_y
)
{
	const double pi = 3.141592653589793;

	const auto columns = n / 2 + 1;
	complex_list_type translated(spectrum.size());
	for (std::size_t position = 0; position < spectrum.size(); ++position)
	{
		const auto k_x = static_cast<double>(position % columns);
		const auto k_y = frequency_of(position / columns, n);
		const auto angle =
			-2.0 * pi * (k_x * shift_x + k_y * shift_y) /
			static_cast<double>(n);
		translated[position] = spectrum[position] * std::polar(1.0, angle);
	}
	return translated;
}

/**
 * @brief The half spectrum of extent m that holds the elements of a half
 * spectrum of extent n at their frequencies, and 0 at the others.
 */
complex_list_type reference_resize(
	const complex_list_type &spectrum,
	std::size_t n,
	std::size_t m
)
{
	const auto columns = m / 2 + 1;
	const auto source_columns = n / 2 + 1;
	const auto copied_columns = std::min(columns, source_columns);

	complex_list_type resized(m * columns);
	for (std::size_t row = 0; row < m; ++row)
	{
		const auto k_y = frequency_of(row, m);
		const bool is_held =
			k_y >= -static_cast<double>(n / 2) &&
			k_y <= static_cast<double>((n - 1) / 2);
		if (!is_held)
		{
			continue;
		}

		const auto source_row = static_cast<std::size_t>(
			k_y < 0.0 ? k_y + static_cast<double>(n) : k_y
		);
		for (std::size_t column = 0; column < copied_columns; ++column)
		{
			resized[row * columns + column] =
				spectrum[source_row * source_columns + column];
		}
	}
	return resized;
}

/**
 * @brief An image of n by n pixels sampled from a periodic function whose
 * frequencies are all 3 or less along each axis.
 */
std::vector<double> make_band_limited_image(std::size_t n)
{
	const double turn = 2.0 * 3.141592653589793;

	std::vector<double> image(n * n);
	for (std::size_t position = 0; position < image.size(); ++position)
	{
		const auto u =
			static_cast<double>(position % n) / static_cast<double>(n);
		const auto v =
			static_cast<double>(position / n) / static_cast<double>(n);
		image[position] =
			1.5 +
			2.0 * std::cos(turn * u) +
			0.5 * std::cos(turn * (3.0 * u - 2.0 * v) + 0.3) -
			1.25 * std::sin(turn * (2.0 * u + 3.0 * v)) +
			0.75 * std::cos(turn * -3.0 * v + 1.1);
	}
	return image;
}

class spectrum_fixture
	: public cpu_execution_context_fixture
{
protected:
	using average_function = array (*)(
		const_array_ref,
		const execution_context&,
		array*
	);

	using spectrum_function = array (*)(
		const_array_ref,
		std::size_t,
		const execution_context&,
		array*
	);

	template <typename T>
	array make_array(
		const extent_list_type &extents,
		const std::vector<double> &values
	) const
	{
		auto result = empty(
			make_descriptor(extents, numerical_type_of<T>::value),
			memory_resource_affinity::device,
			context
		);
		auto *data = static_cast<T*>(result.get_storage()->get_host_ptr());
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			data[i] = static_cast<T>(values[i]);
		}
		return result;
	}

	template <typename T>
	std::vector<double> read(const array &values) const
	{
		extent_list_type extents;
		values.get_descriptor().get_layout().get_extents(extents);
		const auto host = read_host<T>(values, count_of(extents));
		return std::vector<double>(host.begin(), host.end());
	}

	template <typename T>
	array make_complex_array(
		const extent_list_type &extents,
		const complex_list_type &values
	) const
	{
		auto result = empty(
			make_descriptor(
				extents,
				numerical_type_of<std::complex<T>>::value
			),
			memory_resource_affinity::device,
			context
		);
		auto *data = static_cast<std::complex<T>*>(
			result.get_storage()->get_host_ptr()
		);
		for (std::size_t i = 0; i < values.size(); ++i)
		{
			data[i] = std::complex<T>(values[i]);
		}
		return result;
	}

	template <typename T>
	complex_list_type read_complex(const array &values) const
	{
		extent_list_type extents;
		values.get_descriptor().get_layout().get_extents(extents);
		const auto host =
			read_host<std::complex<T>>(values, count_of(extents));
		return complex_list_type(host.begin(), host.end());
	}

	static average_function average_of(std::size_t rank)
	{
		return rank == 2
			? &em::half_spectrum_radial_average_2d
			: &em::half_spectrum_radial_average_3d;
	}

	static spectrum_function spectrum_of(std::size_t rank)
	{
		return rank == 2
			? &em::radial_half_spectrum_2d
			: &em::radial_half_spectrum_3d;
	}
};

} // anonymous namespace

TEST_CASE_METHOD(
	spectrum_fixture,
	"half_spectrum_radial_average should average every shell of every half "
	"spectrum of a batch",
	"[em_spectrum][cpu]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const auto n = GENERATE(as<std::size_t>(), 1, 8, 7);
	const auto core = half_spectrum_extents(rank, n);
	const auto shell_count = n / 2 + 1;
	auto extents = core;
	extents.insert(extents.begin(), 3);
	const auto values = make_values(count_of(extents));

	const auto average = average_of(rank)(
		make_array<double>(extents, values), context, nullptr
	);

	extent_list_type average_extents;
	average.get_descriptor().get_layout().get_extents(average_extents);
	REQUIRE( average_extents == extent_list_type{ 3, shell_count } );

	const auto result = read<double>(average);
	const auto core_count = count_of(core);
	for (std::size_t element = 0; element < 3; ++element)
	{
		const std::vector<double> spectrum(
			values.begin() + static_cast<std::ptrdiff_t>(element * core_count),
			values.begin() +
				static_cast<std::ptrdiff_t>((element + 1) * core_count)
		);
		const auto expected = reference_average(spectrum, core, n);
		for (std::size_t shell = 0; shell < shell_count; ++shell)
		{
			INFO( "rank " << rank << ", n " << n << ", shell " << shell );
			const auto value = result[element * shell_count + shell];
			CHECK( std::abs(value - expected[shell]) < 1e-12 );
		}
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"half_spectrum_radial_average should average in float32, into the "
	"output it is given",
	"[em_spectrum][cpu]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const std::size_t n = 12;
	const auto extents = half_spectrum_extents(rank, n);
	const auto values = make_values(count_of(extents));
	auto out = make_array<float>({ 7 }, std::vector<double>(7, -1.0));

	const auto average = average_of(rank)(
		make_array<float>(extents, values), context, &out
	);

	CHECK( average.get_storage() == out.get_storage() );
	CHECK(
		average.get_descriptor().get_data_type() == numerical_type::float32
	);

	const auto result = read<float>(out);
	const auto expected = reference_average(values, extents, n);
	for (std::size_t shell = 0; shell < 7; ++shell)
	{
		CHECK( std::abs(result[shell] - expected[shell]) < 1e-4 );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"half_spectrum_radial_average_3d should average a view of every other "
	"element of a larger array",
	"[em_spectrum][cpu]"
)
{
	const std::size_t n = 6;
	const extent_list_type extents = { 6, 6, 4 };
	const auto values = make_values(count_of(extents));

	// The half spectrum takes every other row and column of the array.
	const extent_list_type wide = { 6, 12, 8 };
	std::vector<double> spread(count_of(wide), -100.0);
	for (std::size_t position = 0; position < values.size(); ++position)
	{
		const auto z = position / 24;
		const auto y = position / 4 % 6;
		const auto x = position % 4;
		spread[(z * 12 + 2 * y) * 8 + 2 * x] = values[position];
	}
	auto whole = make_array<double>(wide, spread);
	const std::array<dynamic_subscript, 3> subscripts = {{
		slice(0, 6, 1), slice(0, 6, 2), slice(0, 4, 2)
	}};

	const auto average = em::half_spectrum_radial_average_3d(
		subarray(whole, make_span(subscripts)), context
	);

	const auto result = read<double>(average);
	const auto expected = reference_average(values, extents, n);
	REQUIRE( result.size() == expected.size() );
	for (std::size_t shell = 0; shell < expected.size(); ++shell)
	{
		CHECK( std::abs(result[shell] - expected[shell]) < 1e-12 );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"half_spectrum_radial_average_3d should average a volume large enough "
	"to be spread over the threads",
	"[em_spectrum][cpu]"
)
{
	const std::size_t n = 64;
	const auto extents = half_spectrum_extents(3, n);
	const auto values = make_values(count_of(extents));

	const auto result = read<double>(
		em::half_spectrum_radial_average_3d(
			make_array<double>(extents, values), context
		)
	);

	const auto expected = reference_average(values, extents, n);
	REQUIRE( result.size() == expected.size() );
	for (std::size_t shell = 0; shell < expected.size(); ++shell)
	{
		CHECK( std::abs(result[shell] - expected[shell]) < 1e-11 );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"half_spectrum_radial_average should reject a half spectrum that is "
	"not that of a square image or a cubic volume",
	"[em_spectrum][cpu]"
)
{
	CHECK_THROWS_AS(
		em::half_spectrum_radial_average_2d(
			make_array<float>({ 8, 8 }, {}), context
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		em::half_spectrum_radial_average_3d(
			make_array<float>({ 8, 6, 5 }, {}), context
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"radial_half_spectrum should give every element the value of its "
	"shell, and 0 beyond the last shell",
	"[em_spectrum][cpu]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const auto n = GENERATE(as<std::size_t>(), 1, 8, 7);
	const auto core = half_spectrum_extents(rank, n);
	const auto shell_count = n / 2 + 1;

	// Two profiles: the shell s holds 1 + s in the first and 101 + s in the
	// second.
	std::vector<double> profiles(2 * shell_count);
	for (std::size_t i = 0; i < profiles.size(); ++i)
	{
		const auto shell = i % shell_count;
		const auto element = i / shell_count;
		profiles[i] = static_cast<double>(1 + shell + 100 * element);
	}

	const auto spectrum = spectrum_of(rank)(
		make_array<double>({ 2, shell_count }, profiles), n, context, nullptr
	);

	auto expected_extents = core;
	expected_extents.insert(expected_extents.begin(), 2);
	extent_list_type extents;
	spectrum.get_descriptor().get_layout().get_extents(extents);
	REQUIRE( extents == expected_extents );

	const auto result = read<double>(spectrum);
	const auto core_count = count_of(core);
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		const auto shell = shell_of(i % core_count, core, n);
		const auto expected = shell < shell_count
			? profiles[i / core_count * shell_count + shell]
			: 0.0;
		INFO( "rank " << rank << ", n " << n << ", element " << i );
		CHECK( result[i] == expected );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"radial_half_spectrum should write float32 into the output it is given",
	"[em_spectrum][cpu]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const std::size_t n = 10;
	const auto extents = half_spectrum_extents(rank, n);
	const std::vector<double> profile = { 6, 5, 4, 3, 2, 1 };
	auto out = make_array<float>(
		extents, std::vector<double>(count_of(extents), -1.0)
	);

	const auto spectrum = spectrum_of(rank)(
		make_array<float>({ 6 }, profile), n, context, &out
	);

	CHECK( spectrum.get_storage() == out.get_storage() );

	const auto result = read<float>(out);
	for (std::size_t i = 0; i < result.size(); ++i)
	{
		const auto shell = shell_of(i, extents, n);
		const auto expected = shell < 6 ? profile[shell] : 0.0;
		CHECK( result[i] == expected );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"radial_half_spectrum should reject a profile that does not hold a "
	"value per shell of the extent",
	"[em_spectrum][cpu]"
)
{
	CHECK_THROWS_AS(
		em::radial_half_spectrum_2d(make_array<float>({ 4 }, {}), 8, context),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		em::radial_half_spectrum_3d(make_array<float>({ 5 }, {}), 0, context),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"half_spectrum_radial_average should recover the profile "
	"radial_half_spectrum spreads",
	"[em_spectrum][cpu]"
)
{
	const auto rank = GENERATE(as<std::size_t>(), 2, 3);
	const auto n = GENERATE(as<std::size_t>(), 16, 15);
	const auto shell_count = n / 2 + 1;
	const auto profile = make_values(shell_count);

	const auto spectrum = spectrum_of(rank)(
		make_array<double>({ shell_count }, profile), n, context, nullptr
	);
	const auto average = read<double>(
		average_of(rank)(spectrum, context, nullptr)
	);

	REQUIRE( average.size() == shell_count );
	for (std::size_t shell = 0; shell < shell_count; ++shell)
	{
		CHECK( std::abs(average[shell] - profile[shell]) < 1e-12 );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"resize_half_spectrum_2d should give every element the element of the "
	"spectrum at its frequency, or 0",
	"[em_spectrum][cpu]"
)
{
	const auto pair = GENERATE(
		std::make_pair(std::size_t(8), std::size_t(6)),
		std::make_pair(std::size_t(8), std::size_t(5)),
		std::make_pair(std::size_t(7), std::size_t(4)),
		std::make_pair(std::size_t(7), std::size_t(5)),
		std::make_pair(std::size_t(6), std::size_t(8)),
		std::make_pair(std::size_t(5), std::size_t(8)),
		std::make_pair(std::size_t(6), std::size_t(9)),
		std::make_pair(std::size_t(5), std::size_t(9)),
		std::make_pair(std::size_t(8), std::size_t(8)),
		std::make_pair(std::size_t(7), std::size_t(7)),
		std::make_pair(std::size_t(1), std::size_t(1)),
		std::make_pair(std::size_t(1), std::size_t(4)),
		std::make_pair(std::size_t(4), std::size_t(1))
	);
	const auto n = pair.first;
	const auto m = pair.second;
	const auto core_count = count_of(half_spectrum_extents(2, n));
	const auto resized_count = count_of(half_spectrum_extents(2, m));
	const auto values = make_complex_values(2 * 3 * core_count);

	const auto resized = em::resize_half_spectrum_2d(
		make_complex_array<double>({ 2, 3, n, n / 2 + 1 }, values),
		m,
		context
	);

	extent_list_type extents;
	resized.get_descriptor().get_layout().get_extents(extents);
	REQUIRE( extents == extent_list_type{ 2, 3, m, m / 2 + 1 } );
	CHECK(
		resized.get_descriptor().get_data_type() ==
		numerical_type::complex_float64
	);

	const auto result = read_complex<double>(resized);
	for (std::size_t element = 0; element < 6; ++element)
	{
		const auto first =
			values.begin() + static_cast<std::ptrdiff_t>(element * core_count);
		const auto expected = reference_resize(
			complex_list_type(
				first,
				first + static_cast<std::ptrdiff_t>(core_count)
			),
			n,
			m
		);
		for (std::size_t i = 0; i < resized_count; ++i)
		{
			INFO(
				"n " << n << ", m " << m << ", spectrum " << element <<
				", element " << i
			);
			CHECK( result[element * resized_count + i] == expected[i] );
		}
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"resize_half_spectrum_2d should return the spectrum when it is given "
	"the extent of the spectrum",
	"[em_spectrum][cpu]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 8, 7);
	const auto extents = half_spectrum_extents(2, n);
	const auto values = make_complex_values(count_of(extents));

	const auto resized = em::resize_half_spectrum_2d(
		make_complex_array<double>(extents, values), n, context
	);

	CHECK( read_complex<double>(resized) == values );
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"resize_half_spectrum_2d should return the spectrum when it is resized "
	"to a larger extent and back",
	"[em_spectrum][cpu]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 8, 7);
	const auto m = GENERATE(as<std::size_t>(), 12, 11);
	const auto extents = half_spectrum_extents(2, n);
	const auto values = make_complex_values(count_of(extents));

	const auto padded = em::resize_half_spectrum_2d(
		make_complex_array<double>(extents, values), m, context
	);
	const auto restored = em::resize_half_spectrum_2d(padded, n, context);

	INFO( "n " << n << ", m " << m );
	CHECK( read_complex<double>(restored) == values );
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"resize_half_spectrum_2d should give the spectrum of a band limited "
	"image sampled on the extent once scaled by the squared ratio of the "
	"extents",
	"[em_spectrum][cpu]"
)
{
	const auto pair = GENERATE(
		std::make_pair(std::size_t(16), std::size_t(8)),
		std::make_pair(std::size_t(15), std::size_t(9)),
		std::make_pair(std::size_t(8), std::size_t(16)),
		std::make_pair(std::size_t(9), std::size_t(14))
	);
	const auto n = pair.first;
	const auto m = pair.second;
	const auto ratio = static_cast<double>(m) / static_cast<double>(n);

	const auto resized = read_complex<double>(
		em::resize_half_spectrum_2d(
			rfft2(
				make_array<double>({ n, n }, make_band_limited_image(n)),
				context
			),
			m,
			context
		)
	);

	const auto expected = read_complex<double>(
		rfft2(
			make_array<double>({ m, m }, make_band_limited_image(m)),
			context
		)
	);
	REQUIRE( resized.size() == expected.size() );
	for (std::size_t i = 0; i < expected.size(); ++i)
	{
		INFO( "n " << n << ", m " << m << ", element " << i );
		CHECK( std::abs(ratio * ratio * resized[i] - expected[i]) < 1e-10 );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"resize_half_spectrum_2d should resize in float32, into the output it "
	"is given",
	"[em_spectrum][cpu]"
)
{
	const std::size_t n = 12;
	const std::size_t m = 6;
	const auto extents = half_spectrum_extents(2, n);
	const auto resized_extents = half_spectrum_extents(2, m);
	const auto values = make_complex_values(count_of(extents));
	auto out = make_complex_array<float>(
		resized_extents, complex_list_type(count_of(resized_extents), -1.0)
	);

	const auto resized = em::resize_half_spectrum_2d(
		make_complex_array<float>(extents, values), m, context, &out
	);

	CHECK( resized.get_storage() == out.get_storage() );
	CHECK(
		resized.get_descriptor().get_data_type() ==
		numerical_type::complex_float32
	);
	CHECK( read_complex<float>(out) == reference_resize(values, n, m) );
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"resize_half_spectrum_2d should resize half precision spectra",
	"[em_spectrum][cpu]"
)
{
	using element_type = std::complex<float16_t>;
	const std::size_t n = 4;
	const std::size_t m = 6;
	const auto count = count_of(half_spectrum_extents(2, n));
	auto spectrum = empty(
		make_descriptor(
			half_spectrum_extents(2, n),
			numerical_type::complex_float16
		),
		memory_resource_affinity::device,
		context
	);
	auto *data =
		static_cast<element_type*>(spectrum.get_storage()->get_host_ptr());
	complex_list_type values(count);
	for (std::size_t i = 0; i < count; ++i)
	{
		const auto real = static_cast<float>(i) + 1.0F;
		data[i] = element_type(float16_t(real), float16_t(-0.5F * real));
		values[i] = std::complex<double>(real, -0.5F * real);
	}

	const auto resized = em::resize_half_spectrum_2d(spectrum, m, context);

	REQUIRE(
		resized.get_descriptor().get_data_type() ==
		numerical_type::complex_float16
	);
	const auto expected = reference_resize(values, n, m);
	const auto result = read_host<element_type>(resized, expected.size());
	for (std::size_t i = 0; i < expected.size(); ++i)
	{
		INFO( "element " << i );
		CHECK( static_cast<float>(result[i].real()) == expected[i].real() );
		CHECK( static_cast<float>(result[i].imag()) == expected[i].imag() );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"resize_half_spectrum_2d should resize a view of every other element "
	"of a larger array into a reversed view",
	"[em_spectrum][cpu]"
)
{
	const std::size_t n = 6;
	const auto m = GENERATE(as<std::size_t>(), 4, 9);
	const extent_list_type extents = { 6, 4 };
	const auto values = make_complex_values(count_of(extents));

	// The half spectrum takes every other row and column of the array.
	const extent_list_type wide = { 12, 8 };
	complex_list_type spread(count_of(wide), -100.0);
	for (std::size_t position = 0; position < values.size(); ++position)
	{
		const auto y = position / 4;
		const auto x = position % 4;
		spread[2 * y * 8 + 2 * x] = values[position];
	}
	auto whole = make_complex_array<double>(wide, spread);
	const std::array<dynamic_subscript, 2> subscripts = {{
		slice(0, 6, 2), slice(0, 4, 2)
	}};

	// The output starts at the last element of its storage and goes back.
	const auto resized_extents = half_spectrum_extents(2, m);
	const auto resized_count = count_of(resized_extents);
	auto storage = make_complex_array<double>(
		resized_extents, complex_list_type(resized_count, -1.0)
	);
	const std::vector<std::ptrdiff_t> strides = {
		-static_cast<std::ptrdiff_t>(m / 2 + 1), -1
	};
	array out(
		storage.share_storage(),
		array_descriptor(
			strided_layout::make_custom_layout(
				make_span(resized_extents),
				make_span(strides),
				static_cast<std::ptrdiff_t>(resized_count) - 1
			),
			numerical_type::complex_float64
		)
	);

	em::resize_half_spectrum_2d(
		subarray(whole, make_span(subscripts)), m, context, &out
	);

	auto expected = reference_resize(values, n, m);
	std::reverse(expected.begin(), expected.end());
	INFO( "m " << m );
	CHECK( read_complex<double>(storage) == expected );
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"resize_half_spectrum_2d should resize spectra large enough to be "
	"spread over the threads",
	"[em_spectrum][cpu]"
)
{
	const auto batch = GENERATE(as<std::size_t>(), 1, 48);
	const auto enlarges = GENERATE(false, true);
	const std::size_t n = batch == 1 ? 700 : 48;
	const std::size_t m = enlarges ? 3 * n / 2 : n / 2;
	const auto core_count = count_of(half_spectrum_extents(2, n));
	const auto resized_count = count_of(half_spectrum_extents(2, m));
	const auto values = make_complex_values(batch * core_count);

	const auto result = read_complex<double>(
		em::resize_half_spectrum_2d(
			make_complex_array<double>({ batch, n, n / 2 + 1 }, values),
			m,
			context
		)
	);

	REQUIRE( result.size() == batch * resized_count );
	for (std::size_t element = 0; element < batch; ++element)
	{
		const auto first =
			values.begin() + static_cast<std::ptrdiff_t>(element * core_count);
		const auto expected = reference_resize(
			complex_list_type(
				first,
				first + static_cast<std::ptrdiff_t>(core_count)
			),
			n,
			m
		);
		const bool equal = std::equal(
			expected.begin(),
			expected.end(),
			result.begin() +
				static_cast<std::ptrdiff_t>(element * resized_count)
		);
		INFO( "batch " << batch << ", m " << m << ", spectrum " << element );
		CHECK( equal );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"resize_half_spectrum_2d should reject an extent of 0 and an operand "
	"that is not the half spectrum of a square image",
	"[em_spectrum][cpu]"
)
{
	CHECK_THROWS_AS(
		em::resize_half_spectrum_2d(
			make_complex_array<float>({ 8, 5 }, {}), 0, context
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		em::resize_half_spectrum_2d(
			make_complex_array<float>({ 8, 8 }, {}), 6, context
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		em::resize_half_spectrum_2d(
			make_complex_array<float>({ 5 }, {}), 6, context
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		em::resize_half_spectrum_2d(
			make_array<float>({ 8, 5 }, {}), 6, context
		),
		std::invalid_argument
	);
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"translate_half_spectrum_2d should multiply every element by the phase "
	"of its frequency",
	"[em_spectrum][cpu]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 1, 8, 7);
	const auto extents = half_spectrum_extents(2, n);
	const auto values = make_complex_values(count_of(extents));

	const auto translated = em::translate_half_spectrum_2d(
		make_complex_array<double>(extents, values),
		make_array<double>({ 2 }, { 1.25, -2.5 }),
		context
	);

	extent_list_type translated_extents;
	translated.get_descriptor().get_layout().get_extents(translated_extents);
	REQUIRE( translated_extents == extents );
	CHECK(
		translated.get_descriptor().get_data_type() ==
		numerical_type::complex_float64
	);

	const auto result = read_complex<double>(translated);
	const auto expected = reference_translation(values, n, 1.25, -2.5);
	for (std::size_t i = 0; i < expected.size(); ++i)
	{
		INFO( "n " << n << ", element " << i );
		CHECK( std::abs(result[i] - expected[i]) < 1e-11 );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"translate_half_spectrum_2d should move the pixels of the image by a "
	"shift of whole pixels",
	"[em_spectrum][cpu]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 8, 7);
	const std::size_t shift_x = 3;
	const std::size_t shift_y = n - 2;
	const auto image = make_values(n * n);
	std::vector<double> moved(n * n);
	for (std::size_t y = 0; y < n; ++y)
	{
		for (std::size_t x = 0; x < n; ++x)
		{
			const auto row = (y + shift_y) % n;
			const auto column = (x + shift_x) % n;
			moved[row * n + column] = image[y * n + x];
		}
	}

	const auto translated = em::translate_half_spectrum_2d(
		rfft2(make_array<double>({ n, n }, image), context),
		make_array<double>({ 2 }, { 3.0, -2.0 }),
		context
	);

	const auto result = read_complex<double>(translated);
	const auto expected = read_complex<double>(
		rfft2(make_array<double>({ n, n }, moved), context)
	);
	REQUIRE( result.size() == expected.size() );
	for (std::size_t i = 0; i < expected.size(); ++i)
	{
		INFO( "n " << n << ", element " << i );
		CHECK( std::abs(result[i] - expected[i]) < 1e-9 );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"translate_half_spectrum_2d should translate every spectrum of a batch "
	"by every shift of another",
	"[em_spectrum][cpu]"
)
{
	const std::size_t n = 6;
	const auto core = half_spectrum_extents(2, n);
	const auto core_count = count_of(core);
	const auto values = make_complex_values(3 * core_count);
	const std::vector<double> shifts = { 0.5, 1.0, -3.25, 2.0 };

	const auto translated = em::translate_half_spectrum_2d(
		make_complex_array<double>({ 3, n, n / 2 + 1 }, values),
		make_array<double>({ 2, 1, 2 }, shifts),
		context
	);

	extent_list_type extents;
	translated.get_descriptor().get_layout().get_extents(extents);
	REQUIRE( extents == extent_list_type{ 2, 3, n, n / 2 + 1 } );

	const auto result = read_complex<double>(translated);
	for (std::size_t shift = 0; shift < 2; ++shift)
	{
		for (std::size_t element = 0; element < 3; ++element)
		{
			const auto first =
				values.begin() +
				static_cast<std::ptrdiff_t>(element * core_count);
			const auto expected = reference_translation(
				complex_list_type(
					first,
					first + static_cast<std::ptrdiff_t>(core_count)
				),
				n,
				shifts[2 * shift],
				shifts[2 * shift + 1]
			);
			const auto offset = (shift * 3 + element) * core_count;
			for (std::size_t i = 0; i < core_count; ++i)
			{
				INFO(
					"shift " << shift << ", spectrum " << element <<
					", element " << i
				);
				CHECK( std::abs(result[offset + i] - expected[i]) < 1e-11 );
			}
		}
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"translate_half_spectrum_2d should translate in float32, into the "
	"output it is given",
	"[em_spectrum][cpu]"
)
{
	const std::size_t n = 12;
	const auto extents = half_spectrum_extents(2, n);
	const auto values = make_complex_values(count_of(extents));
	auto out = make_complex_array<float>(
		extents, complex_list_type(count_of(extents), -1.0)
	);

	const auto translated = em::translate_half_spectrum_2d(
		make_complex_array<float>(extents, values),
		make_array<float>({ 2 }, { -0.75, 4.5 }),
		context,
		&out
	);

	CHECK( translated.get_storage() == out.get_storage() );
	CHECK(
		translated.get_descriptor().get_data_type() ==
		numerical_type::complex_float32
	);

	const auto result = read_complex<float>(out);
	const auto expected = reference_translation(values, n, -0.75, 4.5);
	for (std::size_t i = 0; i < expected.size(); ++i)
	{
		CHECK( std::abs(result[i] - expected[i]) < 1e-4 );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"translate_half_spectrum_2d should translate views of every other "
	"element of larger arrays",
	"[em_spectrum][cpu]"
)
{
	const std::size_t n = 6;
	const extent_list_type extents = { 6, 4 };
	const auto values = make_complex_values(count_of(extents));

	// The half spectrum takes every other row and column of the array, and
	// the shift every other element.
	const extent_list_type wide = { 12, 8 };
	complex_list_type spread(count_of(wide), -100.0);
	for (std::size_t position = 0; position < values.size(); ++position)
	{
		const auto y = position / 4;
		const auto x = position % 4;
		spread[2 * y * 8 + 2 * x] = values[position];
	}
	auto whole = make_complex_array<double>(wide, spread);
	const std::array<dynamic_subscript, 2> subscripts = {{
		slice(0, 6, 2), slice(0, 4, 2)
	}};
	auto shifts = make_array<double>({ 4 }, { 1.5, 100.0, -0.25, 100.0 });
	const std::array<dynamic_subscript, 1> shift_subscripts = {{
		slice(0, 2, 2)
	}};

	const auto translated = em::translate_half_spectrum_2d(
		subarray(whole, make_span(subscripts)),
		subarray(shifts, make_span(shift_subscripts)),
		context
	);

	const auto result = read_complex<double>(translated);
	const auto expected = reference_translation(values, n, 1.5, -0.25);
	REQUIRE( result.size() == expected.size() );
	for (std::size_t i = 0; i < expected.size(); ++i)
	{
		CHECK( std::abs(result[i] - expected[i]) < 1e-11 );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"translate_half_spectrum_2d should translate spectra large enough to "
	"be spread over the threads",
	"[em_spectrum][cpu]"
)
{
	const auto batch = GENERATE(as<std::size_t>(), 1, 48);
	const std::size_t n = batch == 1 ? 256 : 32;
	const auto core_count = count_of(half_spectrum_extents(2, n));
	const auto values = make_complex_values(batch * core_count);

	const auto result = read_complex<double>(
		em::translate_half_spectrum_2d(
			make_complex_array<double>({ batch, n, n / 2 + 1 }, values),
			make_array<double>({ 2 }, { 10.3, -7.6 }),
			context
		)
	);

	REQUIRE( result.size() == values.size() );
	for (std::size_t element = 0; element < batch; ++element)
	{
		const auto first =
			values.begin() + static_cast<std::ptrdiff_t>(element * core_count);
		const auto expected = reference_translation(
			complex_list_type(
				first,
				first + static_cast<std::ptrdiff_t>(core_count)
			),
			n,
			10.3,
			-7.6
		);
		bool equal = true;
		for (std::size_t i = 0; i < core_count; ++i)
		{
			const auto value = result[element * core_count + i];
			equal = equal && std::abs(value - expected[i]) < 1e-10;
		}
		INFO( "batch " << batch << ", spectrum " << element );
		CHECK( equal );
	}
}

TEST_CASE_METHOD(
	spectrum_fixture,
	"translate_half_spectrum_2d should reject operands that are not the "
	"half spectrum of a square image and a shift of its precision",
	"[em_spectrum][cpu]"
)
{
	CHECK_THROWS_AS(
		em::translate_half_spectrum_2d(
			make_complex_array<float>({ 8, 8 }, {}),
			make_array<float>({ 2 }, {}),
			context
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		em::translate_half_spectrum_2d(
			make_complex_array<float>({ 8, 5 }, {}),
			make_array<float>({ 3 }, {}),
			context
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		em::translate_half_spectrum_2d(
			make_complex_array<float>({ 8, 5 }, {}),
			make_array<double>({ 2 }, {}),
			context
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		em::translate_half_spectrum_2d(
			make_array<float>({ 8, 5 }, {}),
			make_array<float>({ 2 }, {}),
			context
		),
		std::invalid_argument
	);
}
