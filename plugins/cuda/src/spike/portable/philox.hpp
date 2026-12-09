// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// A0 spike. The CPU's philox.inl, random_key.inl and standard_normal.inl
// with the portable macro on every function and nothing else changed,
// except the block type, which SPIKE_PHILOX_PLAIN_BLOCK switches from
// std::array to a plain aggregate.

#include "portable.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace rexlib
{
namespace portable
{

#ifdef SPIKE_PHILOX_PLAIN_BLOCK
template <typename T, std::size_t N>
struct block
{
	T values[N];

	REXLIB_PORTABLE_FUNCTION constexpr T& operator[](std::size_t i) noexcept
	{
		return values[i];
	}

	REXLIB_PORTABLE_FUNCTION constexpr const T& operator[](
		std::size_t i
	) const noexcept
	{
		return values[i];
	}
};
#else
template <typename T, std::size_t N>
using block = std::array<T, N>;
#endif

using philox_counter_type = block<std::uint32_t, 4>;
using philox_key_type = block<std::uint32_t, 2>;
using philox_halves_type = block<std::uint64_t, 2>;

enum class philox_domain : std::uint32_t
{
	draw = 0,
	key_derivation = 1
};

namespace detail
{

constexpr std::uint32_t philox_multiplier_0 = 0xD2511F53U;
constexpr std::uint32_t philox_multiplier_1 = 0xCD9E8D57U;
constexpr std::uint32_t philox_weyl_0 = 0x9E3779B9U;
constexpr std::uint32_t philox_weyl_1 = 0xBB67AE85U;
constexpr double inverse_two_to_53 = 1.0 / 9007199254740992.0;
constexpr double two_pi = 6.283185307179586476925;

REXLIB_PORTABLE_FUNCTION inline
void philox_round(
	philox_counter_type &counter,
	const philox_key_type &key
) noexcept
{
	const auto product_0 =
		static_cast<std::uint64_t>(philox_multiplier_0) * counter[0];
	const auto product_1 =
		static_cast<std::uint64_t>(philox_multiplier_1) * counter[2];
	const auto high_0 = static_cast<std::uint32_t>(product_0 >> 32);
	const auto low_0 = static_cast<std::uint32_t>(product_0);
	const auto high_1 = static_cast<std::uint32_t>(product_1 >> 32);
	const auto low_1 = static_cast<std::uint32_t>(product_1);
	counter = {{
		high_1 ^ counter[1] ^ key[0],
		low_1,
		high_0 ^ counter[3] ^ key[1],
		low_0
	}};
}

REXLIB_PORTABLE_FUNCTION inline
std::uint32_t low_word(std::uint64_t value) noexcept
{
	return static_cast<std::uint32_t>(value);
}

REXLIB_PORTABLE_FUNCTION inline
std::uint32_t high_word(std::uint64_t value) noexcept
{
	return static_cast<std::uint32_t>(value >> 32);
}

REXLIB_PORTABLE_FUNCTION inline
std::uint64_t join_words(std::uint32_t low, std::uint32_t high) noexcept
{
	return (static_cast<std::uint64_t>(high) << 32) | low;
}

} // namespace detail

REXLIB_PORTABLE_FUNCTION inline
philox_counter_type make_philox_counter(
	std::uint64_t block,
	std::uint32_t stream,
	philox_domain domain
) noexcept
{
	return {{
		detail::low_word(block),
		detail::high_word(block),
		stream,
		static_cast<std::uint32_t>(domain)
	}};
}

REXLIB_PORTABLE_FUNCTION inline
philox_key_type make_philox_key(std::uint64_t key) noexcept
{
	return {{ detail::low_word(key), detail::high_word(key) }};
}

REXLIB_PORTABLE_FUNCTION inline
philox_halves_type make_philox_halves(
	const philox_counter_type &block
) noexcept
{
	return {{
		detail::join_words(block[0], block[1]),
		detail::join_words(block[2], block[3])
	}};
}

REXLIB_PORTABLE_FUNCTION inline
philox_counter_type philox4x32_10(
	philox_counter_type counter,
	philox_key_type key
) noexcept
{
	detail::philox_round(counter, key);
	for (int round = 1; round < 10; ++round)
	{
		key[0] += detail::philox_weyl_0;
		key[1] += detail::philox_weyl_1;
		detail::philox_round(counter, key);
	}
	return counter;
}

REXLIB_PORTABLE_FUNCTION inline
std::uint64_t derive_key(std::uint64_t key, std::uint64_t data) noexcept
{
	return make_philox_halves(
		philox4x32_10(
			make_philox_counter(data, 0, philox_domain::key_derivation),
			make_philox_key(key)
		)
	)[0];
}

REXLIB_PORTABLE_FUNCTION inline
double uniform_open_closed(std::uint64_t bits) noexcept
{
	return static_cast<double>((bits >> 11) + 1) *
		detail::inverse_two_to_53;
}

REXLIB_PORTABLE_FUNCTION inline
block<double, 2> standard_normal_pair(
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
	const auto radius =
		std::sqrt(-2.0 * std::log(uniform_open_closed(halves[0])));
	const auto angle = detail::two_pi * uniform_open_closed(halves[1]);
	return {{ radius * std::cos(angle), radius * std::sin(angle) }};
}

REXLIB_PORTABLE_FUNCTION inline
double standard_normal(std::uint64_t key, std::uint64_t counter) noexcept
{
	return standard_normal_pair(key, counter / 2)[counter % 2];
}

} // namespace portable
} // namespace rexlib
