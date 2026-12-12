// SPDX-License-Identifier: GPL-3.0-only

#include "fftshift_shift.hpp"

namespace rexlib
{
namespace portable
{

REXLIB_PORTABLE_FUNCTION inline
std::size_t fftshift_shift_policy::shift_amount(std::size_t extent) noexcept
{
	return extent / 2;
}

REXLIB_PORTABLE_FUNCTION inline
std::size_t ifftshift_shift_policy::shift_amount(std::size_t extent) noexcept
{
	return extent - extent / 2;
}

} // namespace portable
} // namespace rexlib
