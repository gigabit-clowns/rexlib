// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_disc.hpp>
#include <backends/cpu/em/skeletons/central_slice/summed_slice.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <rexlib/core/platform/constexpr.hpp>
#include <rexlib/core/span.hpp>

#include <array>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Adds images to the sum of the slices that share a transform.
 *
 * With X a sample of an image, r its radial weight, a and b its sample
 * weights in the numerator and in the denominator, and w and p the weight
 * and the phase factor of a shift, an image adds to a summed slice
 *
 * @code
 * numerator   += r a X (sum over the shifts of w p)
 * denominator += r b (sum over the shifts of w)
 * @endcode
 *
 * at every sample up to the last shell whose radial weight is not 0. A
 * sample whose radial weight is 0 adds nothing, whatever it holds. Nothing
 * past that last shell is read.
 *
 * A row of a summed slice takes nothing from the other rows. Kernels on
 * several threads may add different rows of the images to one summed
 * slice.
 *
 * @tparam T The real type of the operands.
 * @tparam SampleWeight The sample weight policy. See
 * slice_insertion_functor.
 */
template <typename T, typename SampleWeight>
class slice_sum_kernel
{
public:
	using complex_type = std::complex<T>;
	using slice_state_type = typename SampleWeight::template slice_state<T>;

	/**
	 * @brief Number of samples a pass covers.
	 *
	 * The value is a guess. It is not tuned to any machine.
	 */
	static REXLIB_CONST_CONSTEXPR std::size_t chunk_size = 64;

	/**
	 * @brief Construct a kernel.
	 *
	 * @param extent The extent n of a slice.
	 * @param image_core The core of the images.
	 * @param radial_core The core of the radial weights.
	 */
	slice_sum_kernel(
		std::size_t extent,
		const operand_core &image_core,
		const operand_core &radial_core
	);

	/**
	 * @brief Add rows of an image, under some shifts, to a summed slice.
	 *
	 * @param image The image, at its first sample.
	 * @param state The state of the image under the sample weights.
	 * @param radial The radial weights of the image.
	 * @param phases The phase factors of a run of shifts.
	 * @param shifts The shifts to add the image under, as positions in
	 * the run.
	 * @param weights The weight of each of those shifts.
	 * @param first_row The first row to add.
	 * @param last_row The row after the last row to add.
	 * @param sum The summed slice. Its samples change and the marks of
	 * its shells do not.
	 */
	void add(
		const complex_type *image,
		const slice_state_type &state,
		const T *radial,
		const shift_phases<T> &phases,
		span<const std::size_t> shifts,
		span<const T> weights,
		std::size_t first_row,
		std::size_t last_row,
		summed_slice<T> &sum
	);

private:
	using chunk_type = std::array<T, chunk_size>;

	const complex_type* read_row(
		const complex_type *image,
		std::size_t row,
		std::int32_t count
	);

	static void weigh_chunk(
		const complex_type *samples,
		const chunk_type &radial,
		const chunk_type &numerator_weights,
		std::int32_t count,
		chunk_type &real,
		chunk_type &imaginary
	) noexcept;

	static void add_factors(
		const T *x_real,
		const T *x_imaginary,
		T y_real,
		T y_imaginary,
		std::int32_t count,
		chunk_type &factors_real,
		chunk_type &factors_imaginary
	) noexcept;

	static void multiply_chunk(
		const chunk_type &factors_real,
		const chunk_type &factors_imaginary,
		std::int32_t count,
		chunk_type &real,
		chunk_type &imaginary
	) noexcept;

	static void weigh_counts(
		const chunk_type &radial,
		T weight,
		std::int32_t count,
		chunk_type &counts
	) noexcept;

	static void add_chunk(
		const chunk_type &real,
		const chunk_type &imaginary,
		const chunk_type &counts,
		std::int32_t count,
		complex_type *numerator,
		T *denominator
	) noexcept;

	static void add_weighted_samples(
		const chunk_type &radial,
		const chunk_type &real,
		const chunk_type &imaginary,
		const chunk_type &counts,
		std::int32_t count,
		complex_type *numerator,
		T *denominator
	) noexcept;

	std::size_t m_extent;
	std::ptrdiff_t m_row_stride;
	std::ptrdiff_t m_column_stride;
	std::ptrdiff_t m_radial_stride;
	slice_disc m_disc;
	std::vector<complex_type> m_row;
};

} // namespace cpu
} // namespace rexlib

#include "slice_sum_kernel.inl"
