// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/backends/portable/annotations.hpp>

#include <cstdint>

namespace rexlib
{
namespace cuda
{

/**
 * @brief Divides a 32 bit unsigned number by a fixed divisor with a
 * multiplication and a shift.
 *
 * For a divisor d and the least s with 2^s ≥ d, the multiplier is
 * m = ⌊2^32·(2^s − d) / d⌋ + 1, and n / d = (⌊n·m / 2^32⌋ + n) / 2^s,
 * rounded down, for every n below 2^32 (Granlund and Montgomery, "Division
 * by invariant integers using multiplication", 1994), the sum taken in
 * 64 bits.
 */
class fast_divisor
{
public:
	/**
	 * @brief Construct the division by one.
	 */
	REXLIB_PORTABLE_FUNCTION
	fast_divisor() noexcept = default;

	/**
	 * @brief Construct the division by a divisor.
	 *
	 * @param divisor The divisor. Zero is held, as the extent of an empty
	 * axis, and nothing may be divided by it.
	 */
	REXLIB_PORTABLE_FUNCTION
	explicit fast_divisor(std::uint32_t divisor) noexcept
		: m_divisor(divisor)
	{
		if (divisor == 0)
		{
			return;
		}
		while ((std::uint64_t(1) << m_shift) < divisor)
		{
			++m_shift;
		}
		const auto excess = (std::uint64_t(1) << m_shift) - divisor;
		m_multiplier =
			static_cast<std::uint32_t>((excess << 32) / divisor + 1);
	}

	/**
	 * @brief Get the divisor.
	 *
	 * @return std::uint32_t The divisor.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint32_t get_divisor() const noexcept
	{
		return m_divisor;
	}

	/**
	 * @brief Divide a number, rounding down.
	 *
	 * @param number The number. The divisor is not zero.
	 * @return std::uint32_t The quotient.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint32_t divide(std::uint32_t number) const noexcept
	{
		const auto high = (std::uint64_t(number) * m_multiplier) >> 32;
		return static_cast<std::uint32_t>((high + number) >> m_shift);
	}

private:
	std::uint32_t m_divisor = 1;
	std::uint32_t m_multiplier = 1;
	std::uint32_t m_shift = 0;
};

} // namespace cuda
} // namespace rexlib
