// SPDX-License-Identifier: GPL-3.0-only

#include "branchless_ordering.hpp"

#include <rexlib/backends/portable/numerical/ordering.hpp>

#include <cmath>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
typename std::enable_if<std::is_floating_point<T>::value, bool>::type
exceeds_branchless(T x, T y) noexcept
{
	using std::isgreater;
	using std::isnan;

	const unsigned is_greater = isgreater(x, y);
	const unsigned is_first_nan = isnan(x);
	const unsigned is_second_number = !isnan(y);
	return (is_greater | (is_first_nan & is_second_number)) != 0U;
}

template <typename T>
inline
typename std::enable_if<!std::is_floating_point<T>::value, bool>::type
exceeds_branchless(T x, T y) noexcept
{
	return portable::exceeds(x, y);
}

} // namespace cpu
} // namespace rexlib
