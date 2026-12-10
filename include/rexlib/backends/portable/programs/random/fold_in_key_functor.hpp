// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "../../annotations.hpp"

#include <cstdint>

namespace rexlib
{
namespace portable
{

/**
 * @brief The key derived from a key and a value.
 *
 * Computes for one element what the `fold_in_key` operation computes for
 * each. The `split_key` operation computes the same for the position of
 * the element along its last axis.
 */
struct fold_in_key_functor
{
	/**
	 * @brief Derive a key.
	 *
	 * @param key The parent key.
	 * @param data The value folded into it.
	 * @return std::uint64_t The key @ref derive_key derives.
	 */
	REXLIB_PORTABLE_FUNCTION
	std::uint64_t operator()(
		std::uint64_t key,
		std::uint64_t data
	) const noexcept;
};

} // namespace portable
} // namespace rexlib

#include "fold_in_key_functor.inl"
