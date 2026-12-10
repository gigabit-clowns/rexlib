// SPDX-License-Identifier: GPL-3.0-only

#include "tolerance.hpp"

#include <cmath>
#include <sstream>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

tolerance::tolerance() noexcept
	: tolerance(kind::exact, 0, 0.0)
{
}

tolerance::tolerance(
	kind bound_kind,
	std::uint64_t bound,
	double floor
) noexcept
	: m_kind(bound_kind)
	, m_bound(bound)
	, m_floor(floor)
{
}

tolerance tolerance::make_within_ulps(std::uint64_t ulps) noexcept
{
	return tolerance(kind::ulps, ulps, 0.0);
}

tolerance tolerance::make_within_modulus(std::uint64_t epsilons) noexcept
{
	return tolerance(kind::modulus, epsilons, 0.0);
}

tolerance tolerance::make_within_modulus(std::uint64_t epsilons, double floor)
{
	if (!std::isfinite(floor) || floor <= 0.0)
	{
		throw std::invalid_argument(
			"tolerance::make_within_modulus: The floor is not finite and "
			"positive."
		);
	}

	return tolerance(kind::modulus, epsilons, floor);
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

double tolerance::get_floor() const noexcept
{
	return m_floor;
}

std::string tolerance::describe() const
{
	switch (m_kind)
	{
	case kind::ulps:
		return "within " + std::to_string(m_bound) + " ULP";
	case kind::modulus:
	{
		std::ostringstream result;
		result << "within " << m_bound << " epsilons of the modulus";
		if (m_floor != 0.0)
		{
			result << ", taken as " << m_floor << " at least";
		}
		return result.str();
	}
	default:
		return "exact";
	}
}

} // namespace cuda
} // namespace rexlib
