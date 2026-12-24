// SPDX-License-Identifier: GPL-3.0-only

#include "standard_normal.hpp"

#include "philox.hpp"

#include <cmath>

namespace rexlib
{
namespace portable
{

namespace detail
{

constexpr double inverse_two_to_53 = 1.0 / 9007199254740992.0;
constexpr double two_pi = 6.283185307179586476925;

} // namespace detail

REXLIB_PORTABLE_FUNCTION inline
double uniform_open_closed(std::uint64_t bits) noexcept
{
	return static_cast<double>((bits >> 11) + 1) *
		detail::inverse_two_to_53;
}

REXLIB_PORTABLE_FUNCTION inline
std::array<double, 2> standard_normal_arguments(
	std::uint64_t key,
	std::uint64_t block
) noexcept
{
	const auto halves = make_philox_halves(
		philox4x32_10(
			make_philox_counter(block, 0, philox_domain::draw),
			make_philox_key(key)
		)
	);

	return {{
		uniform_open_closed(halves[0]),
		detail::two_pi * uniform_open_closed(halves[1])
	}};
}

REXLIB_PORTABLE_FUNCTION inline
std::array<double, 2> standard_normal_pair(
	std::uint64_t key,
	std::uint64_t block
) noexcept
{
	const auto arguments = standard_normal_arguments(key, block);
	const auto radius = std::sqrt(-2.0 * std::log(arguments[0]));
	const auto angle = arguments[1];

	return {{ radius * std::cos(angle), radius * std::sin(angle) }};
}

REXLIB_PORTABLE_FUNCTION inline
double standard_normal(std::uint64_t key, std::uint64_t counter) noexcept
{
	return standard_normal_pair(key, counter / 2)[counter % 2];
}

} // namespace portable
} // namespace rexlib
