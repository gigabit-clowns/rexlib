// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/hardware/memory_resource_affinity.hpp>
#include <rexlib/core/ndarray/array.hpp>
#include <rexlib/core/ndarray/const_array_ref.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/core/platform/dynamic_shared_object.h>

#include <cstddef>

namespace rexlib
{

class execution_context;

namespace em
{

/**
 * @brief Average the half spectrum of square images over its frequency
 * shells.
 *
 * @param spectrum The half spectra, with the core axes (N, N / 2 + 1).
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The mean of each shell, with the core axis (N / 2 + 1)
 * after the batch axes of @p spectrum.
 *
 * @see half_spectrum_radial_average_2d_operation
 */
REXLIB_API
array half_spectrum_radial_average_2d(
	const_array_ref spectrum,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Average the half spectrum of cubic volumes over its frequency
 * shells.
 *
 * @param spectrum The half spectra, with the core axes (N, N, N / 2 + 1).
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The mean of each shell, with the core axis (N / 2 + 1)
 * after the batch axes of @p spectrum.
 *
 * @see half_spectrum_radial_average_3d_operation
 */
REXLIB_API
array half_spectrum_radial_average_3d(
	const_array_ref spectrum,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Count the frequencies of the spectrum of a square image in each
 * frequency shell.
 *
 * The counts are over the full spectrum, as
 * half_spectrum_radial_average_2d takes its means: the mean of a shell
 * times its count is the sum over the shell.
 *
 * With an even N the last shell counts the frequencies whose x or y
 * component is N / 2 or -N / 2, which the sums of correlate_ctf_slices
 * leave out.
 *
 * @param extent The number of pixels N along each axis of the image.
 * @param data_type The element type of the counts, float32 or float64. A
 * count it does not represent is rounded to the nearest value.
 * @param affinity Affinity used to select the memory resource where the
 * array is allocated.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The number of frequencies of each shell, of shape
 * (N / 2 + 1).
 *
 * @throws std::invalid_argument When @p extent is zero or @p data_type is
 * neither float32 nor float64.
 *
 * @see half_spectrum_radial_count_2d_operation
 */
REXLIB_API
array half_spectrum_radial_count_2d(
	std::size_t extent,
	numerical_type data_type,
	memory_resource_affinity affinity,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Count the frequencies of the spectrum of a cubic volume in each
 * frequency shell.
 *
 * The counts are over the full spectrum, as
 * half_spectrum_radial_average_3d takes its means: the mean of a shell
 * times its count is the sum over the shell.
 *
 * @param extent The number of voxels N along each axis of the volume.
 * @param data_type The element type of the counts, float32 or float64. A
 * count it does not represent is rounded to the nearest value.
 * @param affinity Affinity used to select the memory resource where the
 * array is allocated.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The number of frequencies of each shell, of shape
 * (N / 2 + 1).
 *
 * @throws std::invalid_argument When @p extent is zero or @p data_type is
 * neither float32 nor float64.
 *
 * @see half_spectrum_radial_count_3d_operation
 */
REXLIB_API
array half_spectrum_radial_count_3d(
	std::size_t extent,
	numerical_type data_type,
	memory_resource_affinity affinity,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Average the squared modulus of the half spectrum of square images
 * over its frequency shells.
 *
 * It is the radial average of what abs2 gives, computed in double
 * precision.
 *
 * @param spectrum The half spectra, with the core axes (N, N / 2 + 1). They
 * have a complex type of single or double precision.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The mean power of each shell, real, with the core axis
 * (N / 2 + 1) after the batch axes of @p spectrum.
 *
 * @see half_spectrum_radial_power_2d_operation
 */
REXLIB_API
array half_spectrum_radial_power_2d(
	const_array_ref spectrum,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Average the squared modulus of the half spectrum of cubic volumes
 * over its frequency shells.
 *
 * It is the radial average of what abs2 gives, computed in double
 * precision.
 *
 * @param spectrum The half spectra, with the core axes (N, N, N / 2 + 1). They
 * have a complex type of single or double precision.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The mean power of each shell, real, with the core axis
 * (N / 2 + 1) after the batch axes of @p spectrum.
 *
 * @see half_spectrum_radial_power_3d_operation
 */
REXLIB_API
array half_spectrum_radial_power_3d(
	const_array_ref spectrum,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Average Re(conj(a) b) of the half spectra of square images over
 * their frequency shells.
 *
 * The cross power of a half spectrum with itself is what
 * half_spectrum_radial_power_2d gives.
 *
 * @param a The first half spectra, with the core axes (N, N / 2 + 1). They
 * have a complex type of single or double precision.
 * @param b The second half spectra, of the core axes and the type of @p a.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The cross power of each shell, real, with the core axis
 * (N / 2 + 1) after the batch axes of @p a and @p b, which broadcast.
 *
 * @see half_spectrum_radial_cross_power_2d_operation
 */
REXLIB_API
array half_spectrum_radial_cross_power_2d(
	const_array_ref a,
	const_array_ref b,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Average Re(conj(a) b) of the half spectra of cubic volumes over
 * their frequency shells.
 *
 * The cross power of a half spectrum with itself is what
 * half_spectrum_radial_power_3d gives.
 *
 * @param a The first half spectra, with the core axes (N, N, N / 2 + 1). They
 * have a complex type of single or double precision.
 * @param b The second half spectra, of the core axes and the type of @p a.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The cross power of each shell, real, with the core axis
 * (N / 2 + 1) after the batch axes of @p a and @p b, which broadcast.
 *
 * @see half_spectrum_radial_cross_power_3d_operation
 */
REXLIB_API
array half_spectrum_radial_cross_power_3d(
	const_array_ref a,
	const_array_ref b,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Correlate the half spectra of square images over each of their
 * frequency shells: the Fourier ring correlation.
 *
 * It is the cross power of a shell over the square root of the product of
 * the two powers, between -1 and 1, and 0 where either power is 0.
 *
 * @param a The first half spectra, with the core axes (N, N / 2 + 1). They
 * have a complex type of single or double precision.
 * @param b The second half spectra, of the core axes and the type of @p a.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The correlation of each shell, real, with the core axis
 * (N / 2 + 1) after the batch axes of @p a and @p b, which broadcast.
 *
 * @see half_spectrum_radial_correlation_2d_operation
 */
REXLIB_API
array half_spectrum_radial_correlation_2d(
	const_array_ref a,
	const_array_ref b,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Correlate the half spectra of cubic volumes over each of their
 * frequency shells: the Fourier shell correlation.
 *
 * It is the cross power of a shell over the square root of the product of
 * the two powers, between -1 and 1, and 0 where either power is 0.
 *
 * @param a The first half spectra, with the core axes (N, N, N / 2 + 1). They
 * have a complex type of single or double precision.
 * @param b The second half spectra, of the core axes and the type of @p a.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The correlation of each shell, real, with the core axis
 * (N / 2 + 1) after the batch axes of @p a and @p b, which broadcast.
 *
 * @see half_spectrum_radial_correlation_3d_operation
 */
REXLIB_API
array half_spectrum_radial_correlation_3d(
	const_array_ref a,
	const_array_ref b,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Spread a value per frequency shell over the half spectrum of
 * square images.
 *
 * @param profile The value of each shell, with the core axis (N / 2 + 1).
 * @param extent The number of pixels N along each axis of an image.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The half spectra, with the core axes (N, N / 2 + 1) after
 * the batch axes of @p profile.
 *
 * @throws std::invalid_argument When @p extent is zero.
 *
 * @see radial_half_spectrum_2d_operation
 */
REXLIB_API
array radial_half_spectrum_2d(
	const_array_ref profile,
	std::size_t extent,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Spread a value per frequency shell over the half spectrum of
 * cubic volumes.
 *
 * @param profile The value of each shell, with the core axis (N / 2 + 1).
 * @param extent The number of voxels N along each axis of a volume.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The half spectra, with the core axes (N, N, N / 2 + 1)
 * after the batch axes of @p profile.
 *
 * @throws std::invalid_argument When @p extent is zero.
 *
 * @see radial_half_spectrum_3d_operation
 */
REXLIB_API
array radial_half_spectrum_3d(
	const_array_ref profile,
	std::size_t extent,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Sample the half spectra of square images on another extent.
 *
 * Each element of the result holds the element of @p spectrum at its
 * frequency, and 0 when @p spectrum does not hold that frequency. The
 * elements are not scaled.
 *
 * @param spectrum The half spectra, with the core axes (n, n / 2 + 1). They
 * have a complex type.
 * @param extent The number of pixels m along each axis of a resized image.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The resized half spectra, with the core axes
 * (m, m / 2 + 1) after the batch axes of @p spectrum.
 *
 * @throws std::invalid_argument When @p extent is zero.
 *
 * @see resize_half_spectrum_2d_operation
 */
REXLIB_API
array resize_half_spectrum_2d(
	const_array_ref spectrum,
	std::size_t extent,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Sample the half spectra of cubic volumes on another extent.
 *
 * As @ref resize_half_spectrum_2d, for volumes.
 *
 * @param spectrum The half spectra, with the core axes (n, n, n / 2 + 1).
 * They have a complex type.
 * @param extent The number of voxels m along each axis of a resized volume.
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The resized half spectra, with the core axes
 * (m, m, m / 2 + 1) after the batch axes of @p spectrum.
 *
 * @throws std::invalid_argument When @p extent is zero.
 *
 * @see resize_half_spectrum_3d_operation
 */
REXLIB_API
array resize_half_spectrum_3d(
	const_array_ref spectrum,
	std::size_t extent,
	const execution_context &context,
	array *out = nullptr
);

/**
 * @brief Translate square images through their half spectra.
 *
 * @param spectrum The half spectra of the images, with the core axes
 * (n, n / 2 + 1).
 * @param shift The translation (x, y) of each image, in pixels, with the
 * core axis (2).
 * @param context The execution context used for dispatching.
 * @param out Optional output parameter to be re-used.
 * @return array The half spectra of the images moved by @p shift, with the
 * core axes of @p spectrum after the broadcast batch axes of both inputs.
 *
 * @see translate_half_spectrum_2d_operation
 */
REXLIB_API
array translate_half_spectrum_2d(
	const_array_ref spectrum,
	const_array_ref shift,
	const execution_context &context,
	array *out = nullptr
);

} // namespace em
} // namespace rexlib
