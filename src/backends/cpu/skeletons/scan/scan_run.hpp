// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <array>
#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief A stretch of consecutive elements of a slab of a scan, along the
 * innermost axis of the slab.
 *
 * It is where the stretch starts in every operand, from the start of the
 * slab, and its number of elements.
 *
 * @tparam OperandCount The number of operands of the scan.
 */
template <std::size_t OperandCount>
class scan_run
{
public:
	using offsets_type = std::array<std::ptrdiff_t, OperandCount>;

	/**
	 * @brief Construct a run without elements.
	 */
	scan_run() noexcept;

	/**
	 * @brief Construct a run.
	 *
	 * @param offsets The first element of the run in every operand, from
	 * the start of the slab, in elements.
	 * @param count The number of elements of the run.
	 */
	scan_run(const offsets_type &offsets, std::size_t count) noexcept;

	/**
	 * @brief Get where the run starts in an operand.
	 *
	 * @param operand The index of the operand, below the number of
	 * operands.
	 * @return std::ptrdiff_t The offset from the start of the slab, in
	 * elements.
	 */
	std::ptrdiff_t get_offset(std::size_t operand) const noexcept;

	/**
	 * @brief Get the number of elements of the run.
	 *
	 * @return std::size_t The number of elements.
	 */
	std::size_t get_count() const noexcept;

private:
	offsets_type m_offsets;
	std::size_t m_count;
};

} // namespace cpu
} // namespace rexlib

#include "scan_run.inl"
