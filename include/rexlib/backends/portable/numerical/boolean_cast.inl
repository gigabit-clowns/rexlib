// SPDX-License-Identifier: GPL-3.0-only

#include "boolean_cast.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<T>::value, bool>::type
boolean_cast(const T &value) noexcept
{
	return value != T(0);
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<T>::value, bool>::type
boolean_cast(const T &value) noexcept
{
	using part_type = typename T::value_type;
	return value.real() != part_type(0) || value.imag() != part_type(0);
}

} // namespace portable
} // namespace rexlib
