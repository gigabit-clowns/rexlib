// SPDX-License-Identifier: GPL-3.0-only

#include "tolerance.hpp"

namespace rexlib
{
namespace cuda
{

tolerance::tolerance() noexcept
	: tolerance(kind::exact, 0)
{
}

tolerance::tolerance(kind bound_kind, std::uint64_t bound) noexcept
	: m_kind(bound_kind)
	, m_bound(bound)
{
}

tolerance tolerance::make_within_ulps(std::uint64_t ulps) noexcept
{
	return tolerance(kind::ulps, ulps);
}

tolerance tolerance::make_within_modulus(std::uint64_t epsilons) noexcept
{
	return tolerance(kind::modulus, epsilons);
}

bool tolerance::is_exact() const noexcept
{
	return m_kind == kind::exact;
}

bool tolerance::is_relative_to_modulus() const noexcept
{
	return m_kind == kind::modulus;
}

std::uint64_t tolerance::get_ulps() const noexcept
{
	return m_bound;
}

std::uint64_t tolerance::get_epsilons() const noexcept
{
	return m_bound;
}

std::string tolerance::describe() const
{
	switch (m_kind)
	{
	case kind::ulps:
		return "within " + std::to_string(m_bound) + " ULP";
	case kind::modulus:
		return
			"within " + std::to_string(m_bound) + " epsilons of the modulus";
	default:
		return "exact";
	}
}

} // namespace cuda
} // namespace rexlib
