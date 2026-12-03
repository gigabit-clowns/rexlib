// SPDX-License-Identifier: GPL-3.0-only

#include "alternating_sign.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
T alternating_sign<T>::get_x_factor(std::ptrdiff_t x) const noexcept
{
	return (x % 2 == 0) ? T(1) : T(-1);
}

template <typename T>
inline
T alternating_sign<T>::get_row_factor(
	std::ptrdiff_t stored_y,
	std::ptrdiff_t stored_z
) const noexcept
{
	return ((stored_y + stored_z) % 2 == 0) ? T(1) : T(-1);
}

} // namespace cpu
} // namespace rexlib
