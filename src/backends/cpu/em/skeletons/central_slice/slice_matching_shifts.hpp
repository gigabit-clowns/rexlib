// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>
#include <backends/cpu/em/skeletons/central_slice/slice_matching_layout_plan.hpp> // editorconfig-checker-disable-line

#include <rexlib/core/layout/joint_cursor.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The shifts a thread matches an image under.
 *
 * A selection lists the shifts of a run whose score is not minus infinity,
 * with the position of the sum each adds to. The phase factors of a shift
 * are filled when a selection first lists it. They are kept until a
 * selection reads another run.
 *
 * @tparam T The real type of the operands.
 */
template <typename T>
class slice_matching_shifts
{
public:
	/**
	 * @brief Construct the shifts of a thread, with none selected.
	 *
	 * The plan is read for as long as the shifts are used.
	 *
	 * @param plan The plan of the operands.
	 */
	explicit slice_matching_shifts(const slice_matching_layout_plan &plan);

	/**
	 * @brief Select the shifts of a run whose score is not minus infinity.
	 *
	 * @param shifts The shifts, at the first shift of the run.
	 * @param scores The scores, at the score of the first shift of the
	 * run.
	 * @param first_element The position of the sum the first shift of the
	 * run adds to.
	 */
	void select(
		const T *shifts,
		const T *scores,
		std::ptrdiff_t first_element
	);

	/**
	 * @brief Get the number of shifts of a run.
	 *
	 * @return std::size_t The number of shifts.
	 */
	std::size_t get_run_size() const noexcept;

	/**
	 * @brief Get the selected shifts.
	 *
	 * @return span<const std::size_t> The position of each selected shift
	 * in the run, in increasing order.
	 */
	span<const std::size_t> get_indices() const noexcept;

	/**
	 * @brief Get the sums the selected shifts add to.
	 *
	 * @return span<const std::size_t> The position of the sum of each
	 * selected shift, in the order of the shifts.
	 */
	span<const std::size_t> get_elements() const noexcept;

	/**
	 * @brief Get the phase factors of the run.
	 *
	 * @return const shift_phases<T>& The phase factors. Those of the
	 * selected shifts are filled.
	 */
	const shift_phases<T>& get_phases() const noexcept;

private:
	const slice_matching_layout_plan *m_plan;
	shift_phases<T> m_phases;
	std::vector<unsigned char> m_has_phases;
	std::vector<std::size_t> m_indices;
	std::vector<std::size_t> m_elements;
	const T *m_run;
	joint_cursor m_cursor;
};

} // namespace cpu
} // namespace rexlib

#include "slice_matching_shifts.inl"
