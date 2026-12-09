// SPDX-License-Identifier: GPL-3.0-only

#include "tolerance.hpp"

namespace rexlib
{
namespace cuda
{

tolerance::tolerance() noexcept
	: tolerance(true, 0)
{
}

tolerance::tolerance(bool exact, std::uint64_t ulps) noexcept
	: m_exact(exact)
	, m_ulps(ulps)
{
}

tolerance tolerance::make_within_ulps(std::uint64_t ulps) noexcept
{
	return tolerance(false, ulps);
}

bool tolerance::is_exact() const noexcept
{
	return m_exact;
}

std::uint64_t tolerance::get_ulps() const noexcept
{
	return m_ulps;
}

std::string tolerance::describe() const
{
	if (m_exact)
	{
		return "exact";
	}

	return "within " + std::to_string(m_ulps) + " ULP";
}

} // namespace cuda
} // namespace rexlib
