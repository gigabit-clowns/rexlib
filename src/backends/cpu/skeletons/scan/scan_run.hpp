// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief A stretch of consecutive elements of a slab of a scan, along the
 * innermost axis of the slab.
 *
 * It is where the stretch starts in the result and in the value, from the
 * start of the slab, and its number of elements.
 */
class scan_run
{
public:
	/**
	 * @brief Construct a run without elements.
	 */
	scan_run() noexcept;

	/**
	 * @brief Construct a run.
	 *
	 * @param result_offset The first element of the run in the result,
	 * from the start of the slab, in elements.
	 * @param value_offset The first element of the run in the value, from
	 * the start of the slab, in elements.
	 * @param count The number of elements of the run.
	 */
	scan_run(
		std::ptrdiff_t result_offset,
		std::ptrdiff_t value_offset,
		std::size_t count
	) noexcept;

	/**
	 * @brief Get where the run starts in the result.
	 *
	 * @return std::ptrdiff_t The offset from the start of the slab, in
	 * elements.
	 */
	std::ptrdiff_t get_result_offset() const noexcept;

	/**
	 * @brief Get where the run starts in the value.
	 *
	 * @return std::ptrdiff_t The offset from the start of the slab, in
	 * elements.
	 */
	std::ptrdiff_t get_value_offset() const noexcept;

	/**
	 * @brief Get the number of elements of the run.
	 *
	 * @return std::size_t The number of elements.
	 */
	std::size_t get_count() const noexcept;

private:
	std::ptrdiff_t m_result_offset;
	std::ptrdiff_t m_value_offset;
	std::size_t m_count;
};

} // namespace cpu
} // namespace rexlib

#include "scan_run.inl"
