// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstdint>
#include <vector>

namespace rexlib
{
namespace cpu
{

/**
 * @brief The table a Kaiser-Bessel window is read from, in double
 * precision.
 *
 * @see make_kaiser_bessel_table
 */
class kaiser_bessel_table
{
public:
	/**
	 * @brief Construct a table from its values.
	 *
	 * @param values The window at i / @p step_count of the half-width, for
	 * i from 0 to @p step_count, then two zeros.
	 * @param step_count The number of steps from 0 to the half-width.
	 */
	kaiser_bessel_table(std::vector<double> values, std::int32_t step_count);

	/**
	 * @brief Get the values of the table.
	 *
	 * @return const std::vector<double>& The window at i / step count of
	 * the half-width, for i from 0 to the step count, then two zeros.
	 */
	const std::vector<double>& get_values() const noexcept;

	/**
	 * @brief Get the number of steps from 0 to the half-width.
	 *
	 * @return std::int32_t The step count.
	 */
	std::int32_t get_step_count() const noexcept;

private:
	std::vector<double> m_values;
	std::int32_t m_step_count;
};

} // namespace cpu
} // namespace rexlib
