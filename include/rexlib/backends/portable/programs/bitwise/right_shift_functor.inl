// SPDX-License-Identifier: GPL-3.0-only

#include "right_shift_functor.hpp"

#include <type_traits>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T right_shift_functor::operator()(T value, T count) const noexcept
{
	// As unsigned, a negative count is past the bits of the type too.
	using count_type = typename std::make_unsigned<T>::type;
	const auto places = static_cast<count_type>(count);
	const auto last = static_cast<count_type>(8 * sizeof(T) - 1);

	// Two shifts move every bit out, since one by all the bits of the type
	// is undefined.
	return (places <= last)
		? static_cast<T>(value >> places)
		: static_cast<T>((value >> last) >> 1);
}

} // namespace portable
} // namespace rexlib
