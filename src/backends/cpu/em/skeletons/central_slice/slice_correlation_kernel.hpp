// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_match_chunk.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_match_weights.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_row_reader.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_shell_map.hpp>
#include <backends/cpu/loops/layouts/operand_core.hpp>

#include <rexlib/core/span.hpp>

#include <complex>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Correlates a slice with an image under some shifts, shell by
 * shell.
 *
 * With S the slice, X the image, c the transfer of the image and w its
 * match weights, and with v and p the weight and the phase factor of a
 * shift, a correlation adds two sums to every shell. Both are over the
 * samples of the shell within the disc of the match weights.
 *
 * @code
 * cross += sum of w c Re(conj(S) X (sum over the shifts of v p))
 * power += (sum over the shifts of v) (sum of w c^2 |S|^2)
 * @endcode
 *
 * The terms of a sample are computed in the type T. They are added to
 * their shell in double precision, in the order the half spectrum stores
 * the samples. No sample outside the disc is read.
 *
 * @tparam T The real type of the operands.
 */
template <typename T>
class slice_correlation_kernel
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
	slice_correlation_kernel(
		std::size_t extent,
		const operand_core &image_core
	);

	/**
	 * @brief Correlate a slice with an image.
	 *
	 * Without shifts nothing is read and nothing is added.
	 *
	 * @param slice The slice, n contiguous rows of n / 2 + 1 samples.
	 * @param image The image.
	 * @param transfer The transfer of the image, n contiguous rows of
	 * n / 2 + 1 values.
	 * @param weights The match weights of the image.
	 * @param phases The phase factors of a run of shifts.
	 * @param shifts The shifts of the run to correlate under.
	 * @param shift_weights The weight of each of those shifts.
	 * @param cross The cross sum of the shell 0, of n / 2 + 1 shells. The
	 * shells within the disc are added to.
	 * @param power The power sum of the shell 0, likewise.
	 */
	void correlate(
		const complex_type *slice,
		const complex_type *image,
		const T *transfer,
		const slice_match_weights<T> &weights,
		const shift_phases<T> &phases,
		span<const std::size_t> shifts,
		span<const T> shift_weights,
		double *cross,
		double *power
	);

private:
	using chunk_type = slice_match_chunk<T>;
	using value_array_type = typename chunk_type::value_array_type;

	static void multiply_chunk(
		const chunk_type &chunk,
		const value_array_type &factors_real,
		const value_array_type &factors_imaginary,
		std::int32_t count,
		value_array_type &products
	) noexcept;

	void add_chunk(
		const value_array_type &products,
		const value_array_type &powers,
		const std::int32_t *shells,
		std::int32_t count
	) noexcept;

	std::size_t m_extent;
	slice_row_reader<T> m_reader;
	slice_shell_map m_shells;
	std::vector<double> m_cross;
	std::vector<double> m_power;
};

} // namespace cpu
} // namespace rexlib

#include "slice_correlation_kernel.inl"
