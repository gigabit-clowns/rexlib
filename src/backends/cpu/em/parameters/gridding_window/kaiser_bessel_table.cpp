// SPDX-License-Identifier: GPL-3.0-only

#include "kaiser_bessel_table.hpp"

#include <rexlib/core/platform/assert.hpp>

#include <cstddef>
#include <utility>

namespace rexlib
{
namespace cpu
{

kaiser_bessel_table::kaiser_bessel_table(
	std::vector<double> values,
	std::int32_t step_count
)
	: m_values(std::move(values))
	, m_step_count(step_count)
{
	REXLIB_ASSERT(step_count > 0);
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

} // namespace cpu
} // namespace rexlib
