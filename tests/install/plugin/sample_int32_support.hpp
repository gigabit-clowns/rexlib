// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <cstdint>
#include <type_traits>

namespace sample
{

/**
 * @brief Support predicate of the sample backend: it computes in int32
 * alone.
 */
template <typename... Types>
struct sample_int32_support;

template <typename T>
struct sample_int32_support<T>
	: std::is_same<T, std::int32_t>
{
};

template <typename T, typename U>
struct sample_int32_support<T, U>
	: std::integral_constant<
		bool,
		std::is_same<T, std::int32_t>::value &&
		std::is_same<U, std::int32_t>::value
	>
{
};

} // namespace sample
