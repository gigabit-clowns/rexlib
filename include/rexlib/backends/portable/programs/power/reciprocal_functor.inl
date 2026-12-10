// SPDX-License-Identifier: GPL-3.0-only

#include "reciprocal_functor.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<T>::value, T>::type
reciprocal_functor::operator()(T x) const noexcept
{
	return T(1) / x;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, T>::type
reciprocal_functor::operator()(const T &x) const noexcept
{
	using part_type = typename T::value_type;
	return T(part_type(1), part_type(0)) / x;
}

} // namespace portable
} // namespace rexlib
