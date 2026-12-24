// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/loop_schedule.hpp>

#include <core/layout/operand_core.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_frequencies.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Batch element kernel averaging what a tally takes of the elements
 * of a half spectrum over its frequency shells.
 *
 * The half spectrum has two or three axes. Its rows, the runs along its
 * last axis, are cut into slabs of consecutive rows: about as many slabs as
 * rows in a slab, which is a plane of a volume. Every slab is summed on
 * its own, shell by shell, and the sums of the slabs are added in order.
 * The slabs depend on the shape of the half spectrum alone, so the result
 * is the same on any number of threads.
 *
 * @tparam Tally What is averaged. `Tally()(sum, multiplicity, element)`
 * returns, in double precision, the sum of a shell with an element added to
 * it as many times as frequencies it stands for.
 * @tparam Out The type of the averages.
 * @tparam In The type of the half spectrum.
 *
 * @see half_spectrum_value_tally
 * @see half_spectrum_power_tally
 */
template <typename Tally, typename Out, typename In>
class half_spectrum_radial_average_kernel
{
public:
	/**
	 * @brief Construct the kernel of a program.
	 *
	 * @param spectrum_core The core of the half spectrum: two or three
	 * axes of extents (N, N / 2 + 1) or (N, N, N / 2 + 1).
	 * @param average_stride The stride of the averages, in elements.
	 */
	half_spectrum_radial_average_kernel(
		const operand_core &spectrum_core,
		std::ptrdiff_t average_stride
	) noexcept;

	/**
	 * @brief Average the half spectrum of a batch element.
	 *
	 * @param plan The plan of the program. Not read.
	 * @param inner The threads to spread the slabs over.
	 * @param average Receives the mean of each shell.
	 * @param spectrum The half spectrum.
	 */
	void operator()(
		const batched_core_layout_plan &plan,
		const loop_schedule &inner,
		Out *average,
		const In *spectrum
	) const;

	/**
	 * @brief Get the cost of averaging one batch element.
	 *
	 * @return std::size_t The number of elements of the half spectrum.
	 */
	std::size_t get_element_cost() const noexcept;

	/**
	 * @brief Get the iterations of an average that may be spread.
	 *
	 * @return std::size_t The number of elements of the half spectrum.
	 */
	std::size_t get_inner_count() const noexcept;

	/**
	 * @brief Get the number of slabs the rows are cut into.
	 *
	 * @return std::size_t The number of slabs.
	 */
	std::size_t get_slab_count() const noexcept;

private:
	static std::size_t count_rows(const operand_core &spectrum_core) noexcept;

	void sum_slab(
		std::size_t slab,
		const In *spectrum,
		double *sums,
		std::uint64_t *counts
	) const noexcept;

	operand_core m_spectrum_core;
	std::ptrdiff_t m_average_stride;
	portable::half_spectrum_frequencies m_frequencies;
	std::size_t m_row_count;
	portable::half_spectrum_slabs m_slabs;
};

} // namespace cpu
} // namespace rexlib

#include "half_spectrum_radial_average_kernel.inl"
