// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The frequency shell of an element of a half spectrum, and how it
 * changes along the last axis.
 *
 * The shell of a frequency is its magnitude rounded to the nearest integer.
 * Along the last axis only the frequency of that axis changes, by one per
 * element, so the shell is followed without a square root.
 */
class half_spectrum_shell_run
{
public:
	/**
	 * @brief Construct a run.
	 *
	 * @param leading_squared_radius The sum of the squared frequencies of
	 * the element along every axis but the last.
	 * @param column The frequency of the element along the last axis.
	 */
	half_spectrum_shell_run(
		std::uint64_t leading_squared_radius,
		std::size_t column
	) noexcept;

	/**
	 * @brief Get the shell of the element the run is at.
	 *
	 * @return std::size_t The shell.
	 */
	std::size_t get_shell() const noexcept;

	/**
	 * @brief Move the run to the next element along the last axis.
	 */
	void advance() noexcept;

private:
	std::uint64_t m_squared_radius;
	std::uint64_t m_column;
	std::uint64_t m_shell;
};

} // namespace cpu
} // namespace rexlib

#include "half_spectrum_shell_run.inl"
