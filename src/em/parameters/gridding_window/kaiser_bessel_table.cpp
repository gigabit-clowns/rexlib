// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/parameters/gridding_window/kaiser_bessel_table.hpp>

#include <rexlib/core/platform/assert.hpp>

#include <cmath>
#include <cstddef>
#include <utility>

namespace rexlib
{
namespace em
{

kaiser_bessel_table::kaiser_bessel_table(
	std::vector<double> values,
	std::int32_t step_count,
	double half_width
)
	: m_values(std::move(values))
	, m_step_count(step_count)
	, m_half_width(half_width)
{
	REXLIB_ASSERT(step_count > 0);
	REXLIB_ASSERT(half_width > 0.0);
	REXLIB_ASSERT(
		m_values.size() == static_cast<std::size_t>(step_count) + 3
	);
}

const std::vector<double>& kaiser_bessel_table::get_values() const noexcept
{
	return m_values;
}

std::int32_t kaiser_bessel_table::get_step_count() const noexcept
{
	return m_step_count;
}

double kaiser_bessel_table::get_half_width() const noexcept
{
	return m_half_width;
}

double kaiser_bessel_table::get_scale() const noexcept
{
	return static_cast<double>(m_step_count) / m_half_width;
}

std::int32_t kaiser_bessel_table::get_tap_count() const noexcept
{
	return static_cast<std::int32_t>(std::ceil(2.0 * m_half_width));
}

} // namespace em
} // namespace rexlib
