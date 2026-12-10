// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/functional/projection.hpp>

#include "../fixtures/projection_fixture.hpp"

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/layout/dynamic_subscript.hpp>
#include <rexlib/core/layout/slice.hpp>
#include <rexlib/core/numerical/numerical_type_traits.hpp>
#include <rexlib/em/functional/reconstruction.hpp>
#include <rexlib/em/functional/spectrum.hpp>
#include <rexlib/functional/creation.hpp>
#include <rexlib/functional/fourier.hpp>
#include <rexlib/functional/view.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <tuple>
#include <vector>

using namespace rexlib;
using namespace rexlib::test::projection_cases;

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should give the spectrum of the projection along z for "
	"the identity transform",
	"[em_projection]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto h = n / 2 + 1;
	const auto values = make_values(n * n * n, 3);
	std::vector<double> projection(n * n, 0.0);
	for (std::size_t z = 0; z < n; ++z)
	for (std::size_t i = 0; i < n * n; ++i)
	{
		projection[i] += values[z * n * n + i];
	}

	const auto slice = extract_one(
		rfft3(make_array<double>({ n, n, n }, values), context),
		make_transform(identity, 0, 0),
		n,
		em::gridding_window::nearest()
	);

	const auto expected = read_complex<double>(
		rfft2(make_array<double>({ n, n }, projection), context)
	);
	REQUIRE( slice.size() == expected.size() );
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		const auto k_x = static_cast<std::ptrdiff_t>(column);
		const auto k_y = frequency_of(row, n);
		const auto index = row * h + column;
		INFO( "n " << n << " frequency (" << k_x << ", " << k_y << ")" );
		if (is_extracted(k_x, k_y, n))
		{
			CHECK( std::abs(slice[index] - expected[index]) <= 1e-10 );
		}
		else
		{
			CHECK( slice[index] == complex_type(0.0) );
		}
	}
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should map the image axes through the rows of the "
	"transform and move the image by its translation",
	"[em_projection]"
)
{
	// The image x axis is the volume z axis and the image y axis the volume
	// y axis, so the image is the projection along x. The translation rolls
	// it by 2 pixels along x and 3 along y.
	const auto n = GENERATE(as<std::size_t>(), 7, 8);
	const auto h = n / 2 + 1;
	const auto values = make_values(n * n * n, 5);
	std::vector<double> projection(n * n, 0.0);
	for (std::size_t z = 0; z < n; ++z)
	for (std::size_t y = 0; y < n; ++y)
	for (std::size_t x = 0; x < n; ++x)
	{
		projection[((y + 3) % n) * n + (z + 2) % n] +=
			values[(z * n + y) * n + x];
	}

	const auto slice = extract_one(
		rfft3(make_array<double>({ n, n, n }, values), context),
		make_transform({{ 0, 0, 1, 0, 1, 0, 1, 0, 0 }}, 2, 3),
		n,
		em::gridding_window::nearest()
	);

	const auto expected = read_complex<double>(
		rfft2(make_array<double>({ n, n }, projection), context)
	);
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		const auto k_x = static_cast<std::ptrdiff_t>(column);
		const auto k_y = frequency_of(row, n);
		const auto index = row * h + column;
		INFO( "n " << n << " frequency (" << k_x << ", " << k_y << ")" );
		if (is_extracted(k_x, k_y, n))
		{
			CHECK( std::abs(slice[index] - expected[index]) <= 1e-10 );
		}
		else
		{
			CHECK( slice[index] == complex_type(0.0) );
		}
	}
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should sum the voxels around every frequency with the "
	"weights of the trilinear window",
	"[em_projection]"
)
{
	std::size_t n = 0;
	std::size_t volume_extent = 0;
	std::tie(n, volume_extent) = GENERATE(
		table<std::size_t, std::size_t>({
			{ 8, 8 }, { 8, 16 }, { 7, 14 }, { 7, 15 }, { 8, 13 }, { 6, 9 }
		})
	);
	const auto h = n / 2 + 1;
	const auto transform = make_transform(skewed, 1.3, -0.7);
	auto radial_weights = make_values(h, 7);
	radial_weights[1] = 0.0;

	const auto volume = make_volume_spectrum<double>(volume_extent, 11);
	const auto slice = read_complex<double>(
		em::extract_slices(
			volume,
			make_transforms<double>({ transform }),
			make_array<double>({ h }, radial_weights),
			n,
			em::gridding_window::linear(),
			context
		)
	);

	const auto expected = reference_slice(
		read_complex<double>(volume),
		volume_extent,
		transform,
		radial_weights,
		n
	);
	REQUIRE( slice.size() == expected.size() );
	const auto tolerance = 1e-11 * largest_magnitude(expected);
	for (std::size_t i = 0; i < expected.size(); ++i)
	{
		INFO( "n " << n << " N " << volume_extent << " element " << i );
		CHECK( std::abs(slice[i] - expected[i]) <= tolerance );
	}
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should be the adjoint of insert_slices over full "
	"spectra",
	"[em_projection]"
)
{
	std::size_t n = 0;
	std::size_t volume_extent = 0;
	std::tie(n, volume_extent) = GENERATE(
		table<std::size_t, std::size_t>({
			{ 8, 8 }, { 8, 16 }, { 7, 14 }, { 7, 15 }, { 8, 13 }, { 6, 9 }
		})
	);
	const auto window = GENERATE(
		em::gridding_window::nearest(),
		em::gridding_window::linear(),
		em::gridding_window::kaiser_bessel(1.9, 15.0)
	);

	const std::vector<transform_type> transforms = {
		make_transform(identity, 0, 0),
		make_transform(skewed, 1.3, -0.7),
		make_transform({{ 0, 0, 1, 0, 1, 0, 1, 0, 0 }}, -2.25, 0.5)
	};

	INFO(
		"n " << n << " N " << volume_extent <<
		" half-width " << window.get_half_width()
	);
	// Measured outside the assertions, where a skip is not a failure.
	const auto double_gap =
		measure_adjoint_gap<double>(n, volume_extent, window, transforms);
	const auto float_gap =
		measure_adjoint_gap<float>(n, volume_extent, window, transforms);

	CHECK( double_gap <= 1e-10 );
	CHECK( float_gap <= 1e-4 );
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should project a Gaussian blob onto the image point its "
	"transform maps the blob to",
	"[em_projection]"
)
{
	const std::size_t n = 16;
	const std::size_t volume_extent = 32;
	const auto h = n / 2 + 1;
	const double width = 1.5;
	const std::array<double, 3> blob = {{ 3.0, -2.0, 1.0 }};

	// A rotation about the axis (1, 2, 2) / 3 by 50 degrees, and a
	// translation of a fraction of a pixel.
	const auto angle = 50.0 * pi / 180.0;
	const std::array<double, 3> axis = {{ 1.0 / 3, 2.0 / 3, 2.0 / 3 }};
	const auto c = std::cos(angle);
	const auto s = std::sin(angle);
	const std::array<double, 9> rotation = {{
		c + axis[0] * axis[0] * (1 - c),
		axis[0] * axis[1] * (1 - c) - axis[2] * s,
		axis[0] * axis[2] * (1 - c) + axis[1] * s,
		axis[1] * axis[0] * (1 - c) + axis[2] * s,
		c + axis[1] * axis[1] * (1 - c),
		axis[1] * axis[2] * (1 - c) - axis[0] * s,
		axis[2] * axis[0] * (1 - c) - axis[1] * s,
		axis[2] * axis[1] * (1 - c) + axis[0] * s,
		c + axis[2] * axis[2] * (1 - c)
	}};
	const auto transform = make_transform(rotation, 0.75, -1.5);

	const auto volume_centre = static_cast<double>(volume_extent / 2);
	std::vector<double> values(volume_extent * volume_extent * volume_extent);
	for (std::size_t z = 0; z < volume_extent; ++z)
	for (std::size_t y = 0; y < volume_extent; ++y)
	for (std::size_t x = 0; x < volume_extent; ++x)
	{
		const auto dx = static_cast<double>(x) - volume_centre - blob[0];
		const auto dy = static_cast<double>(y) - volume_centre - blob[1];
		const auto dz = static_cast<double>(z) - volume_centre - blob[2];
		values[(z * volume_extent + y) * volume_extent + x] = std::exp(
			-(dx * dx + dy * dy + dz * dz) / (2 * width * width)
		);
	}

	const auto slice = extract_one(
		rfft3(
			make_array<double>(
				{ volume_extent, volume_extent, volume_extent }, values
			),
			context
		),
		transform,
		n,
		em::gridding_window::linear()
	);

	// The spectrum of a Gaussian of unit height centred on a point is its
	// mass times a Gaussian, with the phase of the point. The trilinear
	// window dims the volume by sinc^2 of the position over N along each
	// axis, taken here at the centre of the blob.
	const auto two_pi_width_squared = 2 * pi * width * width;
	auto mass = std::pow(two_pi_width_squared, 1.5);
	for (const auto coordinate : blob)
	{
		const auto argument =
			pi * coordinate / static_cast<double>(volume_extent);
		const auto sinc = std::sin(argument) / argument;
		mass *= sinc * sinc;
	}
	const auto image_centre = static_cast<double>(n / 2);
	const std::array<double, 2> point = {{
		image_centre + transform[3] +
			transform[0] * blob[0] + transform[1] * blob[1] +
			transform[2] * blob[2],
		image_centre + transform[7] +
			transform[4] * blob[0] + transform[5] * blob[1] +
			transform[6] * blob[2]
	}};

	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		const auto k_x = static_cast<std::ptrdiff_t>(column);
		const auto k_y = frequency_of(row, n);
		if (!is_extracted(k_x, k_y, n))
		{
			continue;
		}

		const auto f_x = static_cast<double>(k_x) / static_cast<double>(n);
		const auto f_y = static_cast<double>(k_y) / static_cast<double>(n);
		const auto expected =
			mass *
			std::exp(-pi * two_pi_width_squared * (f_x * f_x + f_y * f_y)) *
			make_phase(-(f_x * point[0] + f_y * point[1]));
		INFO( "frequency (" << k_x << ", " << k_y << ")" );
		CHECK( std::abs(slice[row * h + column] - expected) <= 0.05 * mass );
	}
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should give every volume and transform of a batch its "
	"slice, in float32 and into the output it is given",
	"[em_projection]"
)
{
	const std::size_t n = 8;
	const std::size_t volume_extent = 12;
	const auto h = n / 2 + 1;
	const auto volume_h = volume_extent / 2 + 1;
	const auto window = em::gridding_window::linear();
	const std::vector<transform_type> transforms = {
		make_transform(identity, 0.5, 0),
		make_transform(skewed, 1.3, -0.7),
		make_transform({{ 0, 0, 1, 0, 1, 0, 1, 0, 0 }}, -2.25, 0.5)
	};
	const auto radial = make_values(h, 23);

	std::vector<complex_list_type> spectra;
	complex_list_type stacked;
	for (unsigned seed = 0; seed < 2; ++seed)
	{
		spectra.push_back(
			read_complex<float>(
				make_volume_spectrum<float>(volume_extent, 29 + seed)
			)
		);
		stacked.insert(
			stacked.end(), spectra.back().begin(), spectra.back().end()
		);
	}

	auto out = empty(
		make_descriptor({ 2, 3, n, h }, numerical_type::complex_float32),
		memory_resource_affinity::device,
		context
	);
	const auto slices = em::extract_slices(
		make_complex_array<float>(
			{ 2, 1, volume_extent, volume_extent, volume_h }, stacked
		),
		make_transforms<float>(transforms),
		make_array<float>({ h }, radial),
		n,
		window,
		context,
		&out
	);

	REQUIRE( slices.get_storage() == out.get_storage() );
	const auto result = read_complex<float>(slices);
	REQUIRE( result.size() == 2 * 3 * n * h );
	for (std::size_t v = 0; v < 2; ++v)
	for (std::size_t t = 0; t < 3; ++t)
	{
		const auto expected = reference_slice(
			spectra[v], volume_extent, transforms[t], radial, n
		);
		REQUIRE( expected.size() == n * h );
		const auto first = (v * 3 + t) * n * h;
		// Single precision on the CPU is within 3e-7 of the largest
		// magnitude.
		const auto tolerance = 1e-5 * largest_magnitude(expected);
		for (std::size_t i = 0; i < expected.size(); ++i)
		{
			INFO( "volume " << v << " transform " << t << " element " << i );
			CHECK( std::abs(result[first + i] - expected[i]) <= tolerance );
		}
	}
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should read views of every other element of larger "
	"arrays",
	"[em_projection]"
)
{
	const std::size_t n = 6;
	const std::size_t volume_extent = 6;
	const auto h = n / 2 + 1;
	const auto window = em::gridding_window::linear();
	const auto transform = make_transform(skewed, 1.3, -0.7);
	const auto radial = make_values(h, 31);
	const auto spectrum = read_complex<double>(
		make_volume_spectrum<double>(volume_extent, 37)
	);

	complex_list_type wide_spectrum(12 * 12 * 8, complex_type(100.0));
	for (std::size_t z = 0; z < 6; ++z)
	for (std::size_t y = 0; y < 6; ++y)
	for (std::size_t x = 0; x < 4; ++x)
	{
		wide_spectrum[(2 * z * 12 + 2 * y) * 8 + 2 * x] =
			spectrum[(z * 6 + y) * 4 + x];
	}
	std::vector<double> wide_transform(6 * 8, 100.0);
	for (std::size_t row = 0; row < 3; ++row)
	for (std::size_t column = 0; column < 4; ++column)
	{
		wide_transform[2 * row * 8 + 2 * column] = transform[row * 4 + column];
	}
	std::vector<double> wide_radial(2 * h, 100.0);
	for (std::size_t shell = 0; shell < h; ++shell)
	{
		wide_radial[2 * shell] = radial[shell];
	}

	auto volume = make_complex_array<double>({ 12, 12, 8 }, wide_spectrum);
	auto transforms = make_array<double>({ 6, 8 }, wide_transform);
	auto radial_weights = make_array<double>({ 2 * h }, wide_radial);
	const std::array<dynamic_subscript, 3> volume_subscripts = {{
		slice(0, 6, 2), slice(0, 6, 2), slice(0, 4, 2)
	}};
	const std::array<dynamic_subscript, 2> transform_subscripts = {{
		slice(0, 3, 2), slice(0, 4, 2)
	}};
	const std::array<dynamic_subscript, 1> radial_subscripts = {{
		slice(0, h, 2)
	}};

	const auto slices = read_complex<double>(
		em::extract_slices(
			subarray(volume, make_span(volume_subscripts)),
			subarray(transforms, make_span(transform_subscripts)),
			subarray(radial_weights, make_span(radial_subscripts)),
			n,
			window,
			context
		)
	);

	const auto expected = read_complex<double>(
		em::extract_slices(
			make_complex_array<double>({ 6, 6, 4 }, spectrum),
			make_transforms<double>({ transform }),
			make_array<double>({ h }, radial),
			n,
			window,
			context
		)
	);
	REQUIRE( slices.size() == expected.size() );
	CHECK( std::equal(slices.begin(), slices.end(), expected.begin()) );
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should give the slices of a batch large enough for a "
	"device to split it the slices of their own calls",
	"[em_projection]"
)
{
	const std::size_t n = 64;
	const std::size_t volume_extent = 64;
	const auto h = n / 2 + 1;
	const auto window = em::gridding_window::linear();
	const std::size_t count = 48;
	std::vector<transform_type> transforms;
	for (std::size_t b = 0; b < count; ++b)
	{
		auto matrix = skewed;
		matrix[0] += 0.01 * static_cast<double>(b);
		transforms.push_back(make_transform(matrix, 0.25, -0.5));
	}
	const auto volume = make_volume_spectrum<double>(volume_extent, 41);
	const auto radial_weights =
		make_array<double>({ h }, std::vector<double>(h, 1.0));

	const auto batch = read_complex<double>(
		em::extract_slices(
			volume,
			make_transforms<double>(transforms),
			radial_weights,
			n,
			window,
			context
		)
	);

	REQUIRE( batch.size() == count * n * h );
	for (const std::size_t b : { std::size_t(0), count / 2, count - 1 })
	{
		const auto single = read_complex<double>(
			em::extract_slices(
				volume,
				make_transforms<double>({ transforms[b] }),
				radial_weights,
				n,
				window,
				context
			)
		);
		const auto first = b * n * h;
		const auto tolerance = 1e-11 * largest_magnitude(single);
		for (std::size_t i = 0; i < single.size(); ++i)
		{
			INFO( "slice " << b << " element " << i );
			CHECK( std::abs(batch[first + i] - single[i]) <= tolerance );
		}
	}
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices with a translation should give the slices without it, "
	"translated by translate_half_spectrum_2d",
	"[em_projection]"
)
{
	const auto n = GENERATE(as<std::size_t>(), 9, 12);
	const std::size_t volume_extent = 2 * n;
	const auto window = em::gridding_window::kaiser_bessel(1.9, 15.0);
	const auto volume = make_volume_spectrum<double>(volume_extent, 43);

	const auto moved =
		extract_one(volume, make_transform(skewed, 1.3, -0.7), n, window);

	const auto h = n / 2 + 1;
	const auto translated = read_complex<double>(
		em::translate_half_spectrum_2d(
			em::extract_slices(
				volume,
				make_transforms<double>({ make_transform(skewed, 0, 0) }),
				make_array<double>({ h }, std::vector<double>(h, 1.0)),
				n,
				window,
				context
			),
			make_array<double>({ 2 }, { 1.3, -0.7 }),
			context
		)
	);
	REQUIRE( moved.size() == translated.size() );
	const auto tolerance = 1e-12 * largest_magnitude(moved);
	for (std::size_t i = 0; i < moved.size(); ++i)
	{
		INFO( "n " << n << " element " << i );
		CHECK( std::abs(moved[i] - translated[i]) <= tolerance );
	}
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should reject operands that are not the half spectrum "
	"of a cubic volume, 3x4 transforms and a weight per shell, of one "
	"precision",
	"[em_projection]"
)
{
	const auto window = em::gridding_window::linear();
	const auto extract = [&] (
		const array &volume,
		const array &transforms,
		const array &radial_weights,
		std::size_t extent
	)
	{
		return em::extract_slices(
			volume, transforms, radial_weights, extent, window, context
		);
	};

	const auto accepted = extract(
		make_complex_array<float>({ 8, 8, 5 }, {}),
		make_array<float>({ 3, 4 }, std::vector<double>(12, 0.0)),
		make_array<float>({ 4 }, std::vector<double>(4, 0.0)),
		6
	);
	CHECK( accepted.get_storage() != nullptr );
	CHECK_THROWS_AS(
		extract(
			make_complex_array<float>({ 8, 6, 5 }, {}),
			make_array<float>({ 3, 4 }, {}),
			make_array<float>({ 4 }, {}),
			6
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		extract(
			make_complex_array<float>({ 8, 8, 8 }, {}),
			make_array<float>({ 3, 4 }, {}),
			make_array<float>({ 4 }, {}),
			6
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		extract(
			make_complex_array<float>({ 8, 8, 5 }, {}),
			make_array<float>({ 4, 4 }, {}),
			make_array<float>({ 4 }, {}),
			6
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		extract(
			make_complex_array<float>({ 8, 8, 5 }, {}),
			make_array<float>({ 3, 4 }, {}),
			make_array<float>({ 5 }, {}),
			6
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		extract(
			make_complex_array<float>({ 8, 8, 5 }, {}),
			make_array<double>({ 3, 4 }, {}),
			make_array<float>({ 4 }, {}),
			6
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		extract(
			make_array<float>({ 8, 8, 5 }, {}),
			make_array<float>({ 3, 4 }, {}),
			make_array<float>({ 4 }, {}),
			6
		),
		std::invalid_argument
	);
	CHECK_THROWS_AS(
		extract(
			make_complex_array<float>({ 8, 8, 5 }, {}),
			make_array<float>({ 3, 4 }, {}),
			make_array<float>({ 4 }, {}),
			0
		),
		std::invalid_argument
	);
}
