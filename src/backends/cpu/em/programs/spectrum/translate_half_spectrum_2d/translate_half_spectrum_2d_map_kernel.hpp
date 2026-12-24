// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/indices/multidimensional_index.hpp>
#include <backends/cpu/numerical/elementary_run_functions.hpp>

#include <complex>
#include <cstddef>
#include <tuple>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Run kernel translating one image through its half spectrum.
 *
 * The element at the index (i, j) is multiplied by y[i] x[j], the phase
 * factors of the shift along each axis. A run goes along the rows or along
 * the columns of the half spectrum, whichever the innermost axis of the
 * traversal walks.
 *
 * @tparam T The real type of the half spectrum.
 *
 * @see em::translate_half_spectrum_2d_operation
 */
template <typename T>
class translate_half_spectrum_2d_map_kernel
{
public:
	/**
	 * @brief Construct the map of one image.
	 *
	 * @param sincos Evaluates the sine and the cosine.
	 * @param extent The number of pixels n along each axis of the image.
	 * @param shift_x The translation along x, in pixels.
	 * @param shift_y The translation along y, in pixels.
	 */
	translate_half_spectrum_2d_map_kernel(
		sincos_run_function<double> sincos,
		std::size_t extent,
		double shift_x,
		double shift_y
	);

	/**
	 * @brief Translate a run of elements.
	 *
	 * @param pointers The first result element and the first spectrum
	 * element of the run.
	 * @param strides The strides of the result and of the spectrum, in
	 * elements.
	 * @param count The number of elements of the run.
	 * @param index The position of the run within the half spectrum.
	 */
	template <typename OutputStride, typename InputStride>
	void operator()(
		const std::tuple<std::complex<T>*, const std::complex<T>*> &pointers,
		const std::tuple<OutputStride, InputStride> &strides,
		std::size_t count,
		const multidimensional_index &index
	) const noexcept;

private:
	static std::complex<T> multiply(
		const std::complex<T> &x,
		const std::complex<T> &y
	) noexcept;

	std::vector<std::complex<T>> m_y_factors;
	std::vector<std::complex<T>> m_x_factors;
};

} // namespace cpu
} // namespace rexlib

#include "translate_half_spectrum_2d_map_kernel.inl"
