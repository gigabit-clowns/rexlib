// SPDX-License-Identifier: GPL-3.0-only

#include "signed_frequency.hpp"

namespace rexlib
{
namespace portable
{

template <typename Integer>
REXLIB_PORTABLE_FUNCTION inline
Integer signed_frequency(Integer index, Integer extent) noexcept
{
	return index < (extent + 1) / 2 ? index : index - extent;
}

} // namespace portable
} // namespace rexlib
