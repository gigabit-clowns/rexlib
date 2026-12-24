// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/loops/loop_schedule.hpp>

#include <core/layout/operand_core.hpp>

#include <rexlib/backends/portable/em/programs/spectrum/half_spectrum_frequencies.hpp> // editorconfig-checker-disable-line
#include <rexlib/core/dispatch/batched_core_layout_plan.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace rexlib
{
namespace cpu
{

/**
 * @brief Batch element kernel averaging what a tally takes of the elements
 * of one or several half spectra over their frequency shells.
 *
 * The half spectra have two or three axes and the same extents. Their rows,
 * the runs along their last axis, are cut into slabs of consecutive rows:
 * about as many slabs as rows in a slab, which is a plane of a volume. Every
 * slab is summed on its own, shell by shell, and the sums of the slabs are
 * added in order. The slabs depend on the extents of the half spectra
 * alone, so the result is the same on any number of threads.
 *
 * @tparam Tally What is averaged. It names a `sum_type`, what is kept of a
 * shell, whose value-initialized object is that of no elements, and has:
 * - `operator()(sum, multiplicity, elements...)`, the sum of a shell with
 *   the elements at one position of the half spectra added to it as many
 *   times as frequencies they stand for;
 * - `merge(first, second)`, the sum of two parts of a shell;
 * - `finalize(sum, count)`, the value of a shell in double precision, from
 *   its sum and the number of its frequencies.
 * @tparam Out The type of the averages.
 * @tparam Ins The type of each half spectrum.
 *
 * @see half_spectrum_value_tally
 * @see half_spectrum_power_tally
 * @see half_spectrum_cross_power_tally
 * @see half_spectrum_correlation_tally
 */
template <typename Tally, typename Out, typename... Ins>
class half_spectrum_radial_average_kernel
{
public:
	/**
	 * @brief Construct the kernel of a program.
	 *
	 * @param spectrum_cores The core of each half spectrum: two or three
	 * axes of extents (N, N / 2 + 1) or (N, N, N / 2 + 1), the same for all.
	 * @param average_stride The stride of the averages, in elements.
	 */
	half_spectrum_radial_average_kernel(
		const std::array<operand_core, sizeof...(Ins)> &spectrum_cores,
		std::ptrdiff_t average_stride
	) noexcept;

	/**
	 * @brief Average the half spectra of a batch element.
	 *
	 * @param plan The plan of the program. Not read.
	 * @param inner The threads to spread the slabs over.
	 * @param average Receives the value of each shell.
	 * @param spectra The half spectra.
	 */
	void operator()(
		const batched_core_layout_plan &plan,
		const loop_schedule &inner,
		Out *average,
		const Ins *...spectra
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
	using sum_type = typename Tally::sum_type;

	static std::size_t count_rows(const operand_core &spectrum_core) noexcept;

	template <std::size_t... Indices>
	void sum_slabs(
		std::index_sequence<Indices...> indices,
		const loop_schedule &inner,
		sum_type *sums,
		std::uint64_t *counts,
		const Ins *...spectra
	) const;

	template <std::size_t... Indices>
	void sum_slab(
		std::index_sequence<Indices...> indices,
		std::size_t slab,
		sum_type *sums,
		std::uint64_t *counts,
		const Ins *...spectra
	) const noexcept;

	std::array<operand_core, sizeof...(Ins)> m_spectrum_cores;
	std::ptrdiff_t m_average_stride;
	portable::half_spectrum_frequencies m_frequencies;
	std::size_t m_row_count;
	portable::half_spectrum_slabs m_slabs;
};

} // namespace cpu
} // namespace rexlib

#include "half_spectrum_radial_average_kernel.inl"
