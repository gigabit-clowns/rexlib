// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/layouts/operand_core.hpp>
#include <backends/cpu/loops/loop_schedule.hpp>
#include <backends/cpu/skeletons/batched_core/batched_core_layout_plan.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Batch element kernel sampling the half spectrum of a square image
 * on another extent.
 *
 * The spectrum has the core axes (n, n / 2 + 1) and the result
 * (m, m / 2 + 1). A call writes every element of the result once: the
 * element of the spectrum at its frequency, or 0 when the spectrum does not
 * hold that frequency. The threads it is handed share out the rows of the
 * result, and the result does not depend on the split.
 *
 * The result must not overlap the spectrum.
 *
 * @tparam Element The element type of both operands.
 *
 * @see em::resize_half_spectrum_2d_operation
 */
template <typename Element>
class resize_half_spectrum_2d_kernel
{
public:
	/**
	 * @brief Construct the kernel of a program.
	 *
	 * @param resized_core The core of the results, of extents
	 * (m, m / 2 + 1).
	 * @param spectrum_core The core of the spectra, of extents
	 * (n, n / 2 + 1).
	 */
	resize_half_spectrum_2d_kernel(
		const operand_core &resized_core,
		const operand_core &spectrum_core
	) noexcept;

	/**
	 * @brief Resize the spectrum of a batch element.
	 *
	 * @param plan The plan of the program. Not read.
	 * @param inner The threads to spread the rows over.
	 * @param resized Receives the resized spectrum.
	 * @param spectrum The spectrum.
	 */
	void operator()(
		const batched_core_layout_plan &plan,
		const loop_schedule &inner,
		Element *resized,
		const Element *spectrum
	) const;

	/**
	 * @brief Get the cost of resizing one spectrum.
	 *
	 * @return std::size_t The number of elements of a result.
	 */
	std::size_t get_element_cost() const noexcept;

	/**
	 * @brief Get the iterations of a resizing that may be spread.
	 *
	 * @return std::size_t The number of rows of a result.
	 */
	std::size_t get_inner_count() const noexcept;

private:
	void resize_rows(
		std::size_t begin,
		std::size_t end,
		Element *resized,
		const Element *spectrum
	) const noexcept;

	void copy_columns(Element *to, const Element *from) const noexcept;
	void clear_columns(Element *to, std::size_t begin) const noexcept;

	std::size_t m_resized_extent;
	std::size_t m_spectrum_extent;
	std::size_t m_column_count;
	std::size_t m_copied_count;
	std::ptrdiff_t m_resized_row_stride;
	std::ptrdiff_t m_resized_column_stride;
	std::ptrdiff_t m_spectrum_row_stride;
	std::ptrdiff_t m_spectrum_column_stride;
};

} // namespace cpu
} // namespace rexlib

#include "resize_half_spectrum_2d_kernel.inl"
