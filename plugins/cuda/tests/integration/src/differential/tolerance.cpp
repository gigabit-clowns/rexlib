// SPDX-License-Identifier: GPL-3.0-only

#include "tolerance.hpp"

#include <cmath>
#include <sstream>
#include <stdexcept>
#include <utility>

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
	double magnitude,
	distance_function distances
) noexcept
	: m_kind(bound_kind)
	, m_bound(bound)
	, m_magnitude(magnitude)
	, m_distances(std::move(distances))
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

tolerance tolerance::make_within_magnitude(
	std::uint64_t epsilons,
	double magnitude
)
{
	if (!(magnitude > 0.0) || !std::isfinite(magnitude))
	{
		throw std::invalid_argument(
			"tolerance::make_within_magnitude: Expected a positive and "
			"finite magnitude."
		);
	}

	return tolerance(kind::magnitude, epsilons, magnitude);
}

tolerance tolerance::make_within_distances(distance_function distances)
{
	if (!distances)
	{
		throw std::invalid_argument(
			"tolerance::make_within_distances: Expected a function."
		);
	}

	return tolerance(kind::distances, 0, 0.0, std::move(distances));
}

bool tolerance::is_exact() const noexcept
{
	return m_kind == kind::exact;
}

bool tolerance::is_relative_to_modulus() const noexcept
{
	return m_kind == kind::modulus;
}

bool tolerance::is_relative_to_magnitude() const noexcept
{
	return m_kind == kind::magnitude;
}

bool tolerance::is_within_distances() const noexcept
{
	return m_kind == kind::distances;
}

std::uint64_t tolerance::get_ulps() const noexcept
{
	return m_bound;
}

std::uint64_t tolerance::get_epsilons() const noexcept
{
	return m_bound;
}

double tolerance::get_magnitude() const noexcept
{
	return m_magnitude;
}

std::vector<double> tolerance::measure_distances(
	span<const const_array_ref> inputs
) const
{
	return m_distances(inputs);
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
	case kind::magnitude:
	{
		std::ostringstream result;
		result << "within " << m_bound << " epsilons of " << m_magnitude;
		return result.str();
	}
	case kind::distances:
		return "within a distance per element";
	default:
		return "exact";
	}
}

} // namespace cuda
} // namespace rexlib
