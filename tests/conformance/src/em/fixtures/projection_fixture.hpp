// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// The fixture of the projection cases and its helpers, shared by the
// conformance suite and the CPU's cases in the integration suite.

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <rexlib/em/functional/projection.hpp>

#include "../../fixtures/conformance_fixture.hpp"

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

namespace rexlib
{
namespace test
{
namespace projection_cases
{

using extent_list_type = std::vector<std::size_t>;
using complex_type = std::complex<double>;
using complex_list_type = std::vector<complex_type>;
using transform_type = std::array<double, 12>;

const double pi = 3.141592653589793;

inline std::size_t count_of(const extent_list_type &extents)
{
	std::size_t result = 1;
	for (const auto extent : extents)
	{
		result *= extent;
	}
	return result;
}

inline std::vector<double> make_values(std::size_t count, unsigned seed)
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
inline transform_type make_transform(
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
inline std::ptrdiff_t frequency_of(std::size_t index, std::size_t n)
{
	return index < (n + 1) / 2
		? static_cast<std::ptrdiff_t>(index)
		: static_cast<std::ptrdiff_t>(index) - static_cast<std::ptrdiff_t>(n);
}

/**
 * @brief The index of a signed frequency on an axis of n samples.
 */
inline std::size_t index_of(std::ptrdiff_t frequency, std::size_t n)
{
	return static_cast<std::size_t>(
		frequency < 0 ? frequency + static_cast<std::ptrdiff_t>(n) : frequency
	);
}

/**
 * @brief Whether insert_slices inserts the frequency of an element of a
 * slice of extent n.
 */
inline bool is_extracted(std::ptrdiff_t k_x, std::ptrdiff_t k_y, std::size_t n)
{
	const auto half = static_cast<std::ptrdiff_t>(n / 2);
	if (n % 2 == 0 && (k_x == half || std::abs(k_y) == half))
	{
		return false;
	}

	const auto radius = std::sqrt(static_cast<double>(k_x * k_x + k_y * k_y));
	return static_cast<std::ptrdiff_t>(std::floor(radius + 0.5)) <= half;
}

inline std::size_t shell_of(std::ptrdiff_t k_x, std::ptrdiff_t k_y)
{
	const auto radius = std::sqrt(static_cast<double>(k_x * k_x + k_y * k_y));
	return static_cast<std::size_t>(std::floor(radius + 0.5));
}

inline complex_type make_phase(double turns)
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
inline complex_type centred_voxel(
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
inline complex_list_type reference_slice(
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
inline double full_spectrum_product(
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

inline double largest_magnitude(const complex_list_type &values)
{
	double result = 0.0;
	for (const auto &value : values)
	{
		result = std::max(result, std::abs(value));
	}
	return result;
}

class projection_fixture
	: public conformance_fixture
{
protected:
	template <typename T>
	array make_array(
		const extent_list_type &extents,
		const std::vector<double> &values
	) const
	{
		std::vector<T> elements;
		elements.reserve(values.size());
		for (const auto &value : values)
		{
			elements.push_back(static_cast<T>(value));
		}
		if (values.empty())
		{
			// A case that needs only the operand's shape gives no values.
			elements.resize(count_of(extents));
		}
		return rexlib::upload(
			context,
			make_descriptor(extents, numerical_type_of<T>::value),
			elements
		);
	}

	template <typename T>
	array make_complex_array(
		const extent_list_type &extents,
		const complex_list_type &values
	) const
	{
		std::vector<std::complex<T>> elements;
		elements.reserve(values.size());
		for (const auto &value : values)
		{
			elements.push_back(std::complex<T>(value));
		}
		if (values.empty())
		{
			// A case that needs only the operand's shape gives no values.
			elements.resize(count_of(extents));
		}
		return rexlib::upload(
			context,
			make_descriptor(
				extents,
				numerical_type_of<std::complex<T>>::value
			),
			elements
		);
	}

	template <typename T>
	complex_list_type read_complex(const array &values) const
	{
		const auto host = download<std::complex<T>>(values);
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

} // namespace projection_cases
} // namespace test
} // namespace rexlib
