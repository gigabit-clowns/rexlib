// SPDX-License-Identifier: GPL-3.0-only

#include "conjugate_functor.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<T>::value, T>::type
conjugate_functor::operator()(T x) const noexcept
{
	return x;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, T>::type
conjugate_functor::operator()(const T &x) const noexcept
{
	return conj(x);
}

} // namespace portable
} // namespace rexlib
