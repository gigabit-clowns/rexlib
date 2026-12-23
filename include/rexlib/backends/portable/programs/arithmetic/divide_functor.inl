// SPDX-License-Identifier: GPL-3.0-only

#include "divide_functor.hpp"

#include "../../numerical/truncated_division.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<std::is_integral<T>::value, T>::type
divide_functor::operator()(T x, T y) const noexcept
{
	return truncated_div(x, y);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!std::is_integral<T>::value, T>::type
divide_functor::operator()(T x, T y) const noexcept
{
	return static_cast<T>(x / y);
}

} // namespace portable
} // namespace rexlib
