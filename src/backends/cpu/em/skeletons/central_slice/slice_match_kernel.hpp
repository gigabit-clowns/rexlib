// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_match_weights.hpp>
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

namespace detail
{

// Number of samples of a row weighed at a time. The value is a guess. It is
// not tuned to any machine.
REXLIB_CONST_CONSTEXPR std::size_t slice_match_chunk_size = 64;

} // namespace detail

/**
 * @brief Matches a slice against an image under a run of shifts.
 *
 * With S the slice, X the image, c the transfer of the image and w its
 * match weights, a match computes two sums over the samples of the disc of
 * the weights. The power is the sum of w c^2 |S|^2. The cross term of a
 * shift is the sum of w c Re(conj(S) X p), where p is the phase factor of
 * the shift at the sample.
 *
 * The cross term of a shift is summed along each column first, in the type
 * T and in the order the half spectrum stores the rows. The columns are
 * then added in double precision, as the power is. No sample outside the
 * disc is read.
 *
 * @tparam T The real type of the operands.
 */
template <typename T>
class slice_match_kernel
{
public:
	using complex_type = std::complex<T>;

	/**
	 * @brief Construct a kernel.
	 *
	 * @param extent The extent n of the slices.
	 * @param image_core The core of the images, of extents
	 * (n, n / 2 + 1).
	 */
	slice_match_kernel(std::size_t extent, const operand_core &image_core);

	/**
	 * @brief Match a slice against an image.
	 *
	 * @param slice The slice, n contiguous rows of n / 2 + 1 samples.
	 * @param image The image.
	 * @param transfer The transfer of the image, n contiguous rows of
	 * n / 2 + 1 values.
	 * @param weights The match weights of the image.
	 * @param phases The phase factors of a run of shifts.
	 * @param shifts The shifts of the run to match under.
	 * @param cross Receives the cross term of each of those shifts, in
	 * their order.
	 * @return double The power.
	 */
	double match(
		const complex_type *slice,
		const complex_type *image,
		const T *transfer,
		const slice_match_weights<T> &weights,
		const shift_phases<T> &phases,
		span<const std::size_t> shifts,
		double *cross
	);

private:
	using chunk_type = std::array<T, detail::slice_match_chunk_size>;

	const complex_type* read_row(
		const complex_type *image,
		std::size_t row,
		std::int32_t count
	);

	static double weigh_chunk(
		const complex_type *slice,
		const complex_type *image,
		const T *transfer,
		const T *weights,
		std::int32_t count,
		chunk_type &real,
		chunk_type &imaginary
	) noexcept;

	static void add_chunk(
		const chunk_type &real,
		const chunk_type &imaginary,
		std::int32_t count,
		T y_real,
		T y_imaginary,
		T *sums_real,
		T *sums_imaginary
	) noexcept;

	static double fold_columns(
		const T *x_real,
		const T *x_imaginary,
		const T *sums_real,
		const T *sums_imaginary,
		std::int32_t count
	) noexcept;

	std::size_t m_extent;
	std::ptrdiff_t m_row_stride;
	std::ptrdiff_t m_column_stride;
	std::vector<complex_type> m_row;
	std::vector<T> m_sums_real;
	std::vector<T> m_sums_imaginary;
};

} // namespace cpu
} // namespace rexlib

#include "slice_match_kernel.inl"
