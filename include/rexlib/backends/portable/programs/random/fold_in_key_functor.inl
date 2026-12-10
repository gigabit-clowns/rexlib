// SPDX-License-Identifier: GPL-3.0-only

#include "fold_in_key_functor.hpp"

#include "../../random/random_key.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION inline
std::uint64_t fold_in_key_functor::operator()(
	std::uint64_t key,
	std::uint64_t data
) const noexcept
{
	return derive_key(key, data);
}

} // namespace portable
} // namespace rexlib
