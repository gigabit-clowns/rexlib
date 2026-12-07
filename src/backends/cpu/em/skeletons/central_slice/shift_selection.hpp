// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <backends/cpu/em/skeletons/central_slice/shift_phases.hpp>

#include <rexlib/core/layout/joint_layout.hpp>
#include <rexlib/core/span.hpp>

#include <cstddef>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The shifts a thread works under.
 *
 * A run of shifts is the elements of a layout that displaces its operands.
 * One operand holds the shifts and another holds a mark per shift. A
 * selection lists the shifts of a run whose mark is not the one that skips
 * a shift. The phase factors of a shift are filled when a selection first
 * lists it. They are kept until a selection reads another run.
 *
 * @tparam T The real type of the operands.
 */
template <typename T>
class shift_selection
{
public:
	/**
	 * @brief Construct the shifts of a thread, with none selected.
	 *
	 * @param layout The layout of a run of shifts, with offsets of zero.
	 * @param slice_extent The extent n of a slice.
	 * @param shift_operand Position of the shifts in the layout.
	 * @param shift_stride Stride between the two elements of a shift.
	 * @param mark_operand Position of the marks in the layout.
	 * @param skipping_mark The mark of a shift to skip.
	 */
	shift_selection(
		const joint_layout &layout,
		std::size_t slice_extent,
		std::size_t shift_operand,
		std::ptrdiff_t shift_stride,
		std::size_t mark_operand,
		T skipping_mark
	);

	/**
	 * @brief Select the shifts of a run whose mark does not skip them.
	 *
	 * @param shifts The shifts, at the first shift of the run.
	 * @param marks The marks, at the mark of the first shift of the run.
	 */
	void select(const T *shifts, const T *marks);

	/**
	 * @brief Tell whether a selection of a run would list a shift.
	 *
	 * Nothing is selected and no phase factor is filled.
	 *
	 * @param marks The marks, at the mark of the first shift of the run.
	 * @return bool True when the mark of a shift does not skip it.
	 */
	bool selects_any(const T *marks) const noexcept;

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
	 * @brief Get the marks of the selected shifts.
	 *
	 * @return span<const T> The mark of each selected shift when it was
	 * selected, in the order of the selected shifts.
	 */
	span<const T> get_marks() const noexcept;

	/**
	 * @brief Get the offset of an operand of the layout at a shift.
	 *
	 * @param shift Position of the shift in the run.
	 * @param operand Position of the operand in the layout.
	 * @return std::ptrdiff_t The offset from the first shift of the run.
	 */
	std::ptrdiff_t get_offset(
		std::size_t shift,
		std::size_t operand
	) const noexcept;

	/**
	 * @brief Get the phase factors of the run.
	 *
	 * @return const shift_phases<T>& The phase factors. Those of the
	 * selected shifts are filled.
	 */
	const shift_phases<T>& get_phases() const noexcept;

private:
	std::size_t m_operand_count;
	std::size_t m_shift_operand;
	std::ptrdiff_t m_shift_stride;
	std::size_t m_mark_operand;
	T m_skipping_mark;
	std::vector<std::ptrdiff_t> m_offsets;
	shift_phases<T> m_phases;
	std::vector<unsigned char> m_has_phases;
	std::vector<std::size_t> m_indices;
	std::vector<T> m_marks;
	const T *m_run;
};

} // namespace cpu
} // namespace rexlib

#include "shift_selection.inl"
