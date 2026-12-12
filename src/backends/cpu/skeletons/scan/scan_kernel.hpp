// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/platform/attributes.hpp>

#include <cstddef>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The arithmetic of a scan with a reducer.
 *
 * The first element of the result is the lift of the first value. Every
 * other element is the element of the result before it, as it was stored,
 * with its value accumulated through @ref portable::accumulate. Its members
 * compute the same elements whichever of them is used.
 *
 * A stored element is read back as the accumulator of the elements up to
 * it, so the reducer's accumulator is the compute type of the result, and
 * its `finalize` is not called.
 *
 * @tparam Reducer The reducer, as @ref portable::sum_reducer is.
 */
template <typename Reducer>
class scan_kernel
{
public:
	/**
	 * @brief Write the first element of a scan.
	 *
	 * @param result The first element of the result.
	 * @param value The first value.
	 */
	template <typename Out, typename In>
	void seed(Out *result, const In *value) const noexcept;

	/**
	 * @brief Write an element of a scan that follows another.
	 *
	 * @param result The element of the result.
	 * @param previous The element of the result before it.
	 * @param value The value.
	 */
	template <typename Out, typename In>
	void step(
		Out *result,
		const Out *previous,
		const In *value
	) const noexcept;

	/**
	 * @brief Scan a line.
	 *
	 * The result may be the value when both have the same stride.
	 *
	 * @param result The first element of the result.
	 * @param result_stride The stride of the result, in elements.
	 * @param value The first value.
	 * @param value_stride The stride of the value, in elements.
	 * @param count The number of elements of the line.
	 */
	template <typename Out, typename In>
	void scan_line(
		Out *result,
		std::ptrdiff_t result_stride,
		const In *value,
		std::ptrdiff_t value_stride,
		std::size_t count
	) const noexcept;

private:
	REXLIB_NO_UNIQUE_ADDRESS Reducer m_reducer;
};

} // namespace cpu
} // namespace rexlib

#include "scan_kernel.inl"
