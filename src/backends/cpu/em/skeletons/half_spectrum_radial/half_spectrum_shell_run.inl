// SPDX-License-Identifier: GPL-3.0-only

#include "half_spectrum_shell_run.hpp"

#include <rexlib/backends/portable/numerical/rounded_square_root.hpp>

namespace rexlib
{
namespace cpu
{

inline
half_spectrum_shell_run::half_spectrum_shell_run(
	std::uint64_t leading_squared_radius,
	std::size_t column
) noexcept
	: m_squared_radius(
		leading_squared_radius +
		static_cast<std::uint64_t>(column) * static_cast<std::uint64_t>(column)
	)
	, m_column(column)
	, m_shell(portable::rounded_square_root(m_squared_radius))
{
}

inline
std::size_t half_spectrum_shell_run::get_shell() const noexcept
{
	return static_cast<std::size_t>(m_shell);
}

inline
void half_spectrum_shell_run::advance() noexcept
{
	m_squared_radius += 2 * m_column + 1;
	++m_column;

	// A step of one along an axis moves the magnitude by one at most, and
	// so the shell.
	if (m_shell * (m_shell + 1) < m_squared_radius)
	{
		++m_shell;
	}
}

} // namespace cpu
} // namespace rexlib
