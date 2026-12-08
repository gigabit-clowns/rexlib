// SPDX-License-Identifier: GPL-3.0-only

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/functional/projection.hpp>

#include "../../functional/fixtures/cpu_execution_context_fixture.hpp"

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

namespace
{

using extent_list_type = std::vector<std::size_t>;
using complex_type = std::complex<double>;
using complex_list_type = std::vector<complex_type>;
using transform_type = std::array<double, 12>;

const double pi = 3.141592653589793;

std::size_t count_of(const extent_list_type &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

std::vector<double> make_values(std::size_t count, unsigned seed)
{
	std::mt19937 engine(seed);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	std::vector<double> result(count);
	for (auto &value : result)
	{
		value = unit(engine);
	}
	return result;
}

/**
 * @brief A 3x4 transform with any 3x3 matrix and a shift.
 */
transform_type make_transform(
	const std::array<double, 9> &matrix,
	double shift_x,
	double shift_y
)
{
	return {{
		matrix[0], matrix[1], matrix[2], shift_x,
		matrix[3], matrix[4], matrix[5], shift_y,
		matrix[6], matrix[7], matrix[8], 0.0
	}};
}

const std::array<double, 9> identity = {{ 1, 0, 0, 0, 1, 0, 0, 0, 1 }};

/**
 * @brief A matrix that rotates, shears and scales its axes unevenly.
 */
const std::array<double, 9> skewed = {{
	0.62, -0.71, 0.48,
	0.55, 0.83, -0.21,
	-0.37, 0.12, 0.94
}};

/**
 * @brief The signed frequency of an index of an axis of n samples.
 */
std::ptrdiff_t frequency_of(std::size_t index, std::size_t n)
{
	return index < (n + 1) / 2
		? static_cast<std::ptrdiff_t>(index)
		: static_cast<std::ptrdiff_t>(index) - static_cast<std::ptrdiff_t>(n);
}

/**
 * @brief The index of a signed frequency on an axis of n samples.
 */
std::size_t index_of(std::ptrdiff_t frequency, std::size_t n)
{
	return static_cast<std::size_t>(
		frequency < 0 ? frequency + static_cast<std::ptrdiff_t>(n) : frequency
	);
}

/**
 * @brief Whether insert_slices inserts the frequency of an element of a
 * slice of extent n.
 */
bool is_extracted(std::ptrdiff_t k_x, std::ptrdiff_t k_y, std::size_t n)
{
	const auto half = static_cast<std::ptrdiff_t>(n / 2);
	if (n % 2 == 0 && (k_x == half || std::abs(k_y) == half))
	{
		return false;
	}

	const auto radius = std::sqrt(static_cast<double>(k_x * k_x + k_y * k_y));
	return static_cast<std::ptrdiff_t>(std::floor(radius + 0.5)) <= half;
}

std::size_t shell_of(std::ptrdiff_t k_x, std::ptrdiff_t k_y)
{
	const auto radius = std::sqrt(static_cast<double>(k_x * k_x + k_y * k_y));
	return static_cast<std::size_t>(std::floor(radius + 0.5));
}

complex_type make_phase(double turns)
{
	const auto angle = 2 * pi * turns;
	return complex_type(std::cos(angle), std::sin(angle));
}

/**
 * @brief The voxel at a signed frequency of the full spectrum of a volume
 * of extent n, times exp(2 pi i g . C / n).
 *
 * A voxel with a negative x frequency is the conjugate of the stored voxel
 * at -g, unless its x frequency is minus half an even n, which is stored
 * where half of n is.
 *
 * @param spectrum The half spectrum, (n, n, n / 2 + 1) row-major.
 */
complex_type centred_voxel(
	const complex_list_type &spectrum,
	std::size_t n,
	const std::array<std::ptrdiff_t, 3> &g
)
{
	const auto h = n / 2 + 1;
	const auto read = [&] (
		std::ptrdiff_t g_x,
		std::ptrdiff_t g_y,
		std::ptrdiff_t g_z
	)
	{
		const auto index =
			(index_of(g_z, n) * n + index_of(g_y, n)) * h +
			static_cast<std::size_t>(g_x);
		return spectrum[index];
	};

	const auto stored_x = static_cast<std::ptrdiff_t>(index_of(g[0], n));
	const auto voxel = stored_x < static_cast<std::ptrdiff_t>(h)
		? read(stored_x, g[1], g[2])
		: std::conj(read(-g[0], -g[1], -g[2]));
	const auto centre = static_cast<double>(n / 2);
	const auto turns =
		static_cast<double>(g[0] + g[1] + g[2]) * centre /
		static_cast<double>(n);
	return voxel * make_phase(turns);
}

/**
 * @brief The slice extract_slices defines for the trilinear window,
 * computed frequency by frequency from the full spectrum.
 *
 * @param spectrum The half spectrum of the volume, of extent
 * @p volume_extent.
 * @param radial_weights The weight of each of the n / 2 + 1 shells.
 * @return complex_list_type The slice, (n, n / 2 + 1) row-major.
 */
complex_list_type reference_slice(
	const complex_list_type &spectrum,
	std::size_t volume_extent,
	const transform_type &transform,
	const std::vector<double> &radial_weights,
	std::size_t n
)
{
	const auto h = n / 2 + 1;
	const auto half_volume = static_cast<std::ptrdiff_t>(volume_extent / 2);
	const auto scale =
		static_cast<double>(volume_extent) / static_cast<double>(n);
	const auto centre = static_cast<double>(n / 2);

	complex_list_type result(n * h);
	for (std::size_t row = 0; row < n; ++row)
	for (std::size_t column = 0; column < h; ++column)
	{
		const auto k_x = static_cast<std::ptrdiff_t>(column);
		const auto k_y = frequency_of(row, n);
		if (!is_extracted(k_x, k_y, n))
		{
			continue;
		}

		std::array<double, 3> target;
		std::array<std::ptrdiff_t, 3> first;
		for (std::size_t axis = 0; axis < 3; ++axis)
		{
			target[axis] = scale * (
				transform[axis] * static_cast<double>(k_x) +
				transform[4 + axis] * static_cast<double>(k_y)
			);
			first[axis] =
				static_cast<std::ptrdiff_t>(std::floor(target[axis]));
		}

		complex_type sum;
		for (std::ptrdiff_t tap = 0; tap < 8; ++tap)
		{
			std::array<std::ptrdiff_t, 3> g;
			double weight = 1.0;
			bool inside = true;
			for (std::size_t axis = 0; axis < 3; ++axis)
			{
				g[axis] = first[axis] + ((tap >> axis) & 1);
				const auto distance =
					std::abs(static_cast<double>(g[axis]) - target[axis]);
				weight *= std::max(0.0, 1.0 - distance);
				inside = inside && std::abs(g[axis]) <= half_volume;
			}
			if (inside)
			{
				sum += weight * centred_voxel(spectrum, volume_extent, g);
			}
		}

		const auto turns = -(
			static_cast<double>(k_x) * (centre + transform[3]) +
			static_cast<double>(k_y) * (centre + transform[7])
		) / static_cast<double>(n);
		result[row * h + column] =
			radial_weights[shell_of(k_x, k_y)] * make_phase(turns) * sum;
	}
	return result;
}

/**
 * @brief The sum of Re(conj(a) b) over the full spectra two sets of half
 * spectra stand for. An element counts twice, unless its x frequency is 0
 * or half an even extent, which are their own opposites.
 *
 * @param signal_extent The extent of the signals along x.
 */
double full_spectrum_product(
	const complex_list_type &a,
	const complex_list_type &b,
	std::size_t signal_extent
)
{
	const auto column_count = signal_extent / 2 + 1;
	double result = 0.0;
	for (std::size_t i = 0; i < a.size(); ++i)
	{
		const auto column = i % column_count;
		const bool own_opposite =
			column == 0 || 2 * column == signal_extent;
		result +=
			(own_opposite ? 1.0 : 2.0) * std::real(std::conj(a[i]) * b[i]);
	}
	return result;
}

double largest_magnitude(const complex_list_type &values)
{
	double result = 0.0;
	for (const auto &value : values)
	{
		result = std::max(result, std::abs(value));
	}
	return result;
}

class projection_fixture
	: public cpu_execution_context_fixture
{
protected:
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

	template <typename T>
	array make_transforms(const std::vector<transform_type> &transforms) const
	{
		std::vector<double> values;
		for (const auto &transform : transforms)
		{
			values.insert(values.end(), transform.begin(), transform.end());
		}
		return make_array<T>({ transforms.size(), 3, 4 }, values);
	}

	/**
	 * @brief The half spectrum of a cube of random values of extent n.
	 */
	template <typename T>
	array make_volume_spectrum(std::size_t n, unsigned seed) const
	{
		return rfft3(
			make_array<T>({ n, n, n }, make_values(n * n * n, seed)),
			context
		);
	}

	/**
	 * @brief Extract one slice in float64 with every shell weighted by 1.
	 */
	complex_list_type extract_one(
		const array &volume,
		const transform_type &transform,
		std::size_t n,
		const em::gridding_window &window
	) const
	{
		const auto h = n / 2 + 1;
		return read_complex<double>(
			em::extract_slices(
				volume,
				make_transforms<double>({ transform }),
				make_array<double>({ h }, std::vector<double>(h, 1.0)),
				n,
				window,
				context
			)
		);
	}

	/**
	 * @brief Insert random images into a volume and extract slices from a
	 * random volume, with the same transforms and radial weights, and
	 * compare the two products over full spectra.
	 *
	 * @return double The difference of the products, relative to the
	 * product of the norms of the volume and the numerator.
	 */
	template <typename T>
	double measure_adjoint_gap(
		std::size_t n,
		std::size_t volume_extent,
		const em::gridding_window &window,
		const std::vector<transform_type> &transform_list
	) const
	{
		const auto h = n / 2 + 1;
		const auto count = transform_list.size();
		const extent_list_type volume_extents = {
			volume_extent, volume_extent, volume_extent / 2 + 1
		};

		// The last shell has no weight, so the cutoff lies below the
		// corners.
		auto radial = make_values(h, 13);
		radial[1] = 0.0;
		radial[h - 1] = 0.0;
		const auto radial_weights = make_array<T>({ h }, radial);
		const auto transforms = make_transforms<T>(transform_list);
		const auto images = rfft2(
			make_array<T>({ count, n, n }, make_values(count * n * n, 17)),
			context
		);
		const auto volume = make_volume_spectrum<T>(volume_extent, 19);

		auto numerator = zeros(
			make_descriptor(
				volume_extents, numerical_type_of<std::complex<T>>::value
			),
			memory_resource_affinity::device,
			context
		);
		auto denominator = zeros(
			make_descriptor(volume_extents, numerical_type_of<T>::value),
			memory_resource_affinity::device,
			context
		);
		em::insert_slices(
			numerator,
			denominator,
			images,
			transforms,
			make_array<T>({ 2 }, { 0.0, 0.0 }),
			make_array<T>({}, { 1.0 }),
			radial_weights,
			window,
			context,
			&numerator,
			&denominator
		);
		const auto slices = em::extract_slices(
			volume, transforms, radial_weights, n, window, context
		);

		const auto volume_values = read_complex<T>(volume);
		const auto numerator_values = read_complex<T>(numerator);
		const auto inserted = full_spectrum_product(
			volume_values, numerator_values, volume_extent
		);
		const auto extracted = full_spectrum_product(
			read_complex<T>(slices), read_complex<T>(images), n
		);
		const auto scale = std::sqrt(
			full_spectrum_product(
				volume_values, volume_values, volume_extent
			) *
			full_spectrum_product(
				numerator_values, numerator_values, volume_extent
			)
		);
		REQUIRE( scale > 1.0 );
		return std::abs(inserted - extracted) / scale;
	}
};

} // anonymous namespace

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should give the spectrum of the projection along z for "
	"the identity transform",
	"[em_projection][cpu]"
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
	"[em_projection][cpu]"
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
	"[em_projection][cpu]"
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
	"[em_projection][cpu]"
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
	CHECK(
		measure_adjoint_gap<double>(n, volume_extent, window, transforms) <=
		1e-10
	);
	CHECK(
		measure_adjoint_gap<float>(n, volume_extent, window, transforms) <=
		1e-4
	);
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should project a Gaussian blob onto the image point its "
	"transform maps the blob to",
	"[em_projection][cpu]"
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
	"extract_slices should give every volume and transform of a batch the "
	"bits of its own call, in float32 and into the output it is given",
	"[em_projection][cpu]"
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
	const auto radial_weights = make_array<float>({ h }, make_values(h, 23));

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
		radial_weights,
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
		const auto single = read_complex<float>(
			em::extract_slices(
				make_complex_array<float>(
					{ volume_extent, volume_extent, volume_h }, spectra[v]
				),
				make_transforms<float>({ transforms[t] }),
				radial_weights,
				n,
				window,
				context
			)
		);
		REQUIRE( single.size() == n * h );
		const auto first = result.begin() +
			static_cast<std::ptrdiff_t>((v * 3 + t) * n * h);
		INFO( "volume " << v << " transform " << t );
		CHECK( std::equal(single.begin(), single.end(), first) );
	}
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices should read views of every other element of larger "
	"arrays",
	"[em_projection][cpu]"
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
	"extract_slices should give the same slices whether the slices of a "
	"batch or the rows of a slice are spread over the threads",
	"[em_projection][cpu]"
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
		const auto first =
			batch.begin() + static_cast<std::ptrdiff_t>(b * n * h);
		INFO( "slice " << b );
		CHECK( std::equal(single.begin(), single.end(), first) );
	}
}

TEST_CASE_METHOD(
	projection_fixture,
	"extract_slices with a translation should give the slices without it, "
	"translated by translate_half_spectrum_2d",
	"[em_projection][cpu]"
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
	"[em_projection][cpu]"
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

	CHECK_NOTHROW(
		extract(
			make_complex_array<float>({ 8, 8, 5 }, {}),
			make_array<float>({ 3, 4 }, std::vector<double>(12, 0.0)),
			make_array<float>({ 4 }, std::vector<double>(4, 0.0)),
			6
		)
	);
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
