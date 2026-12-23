// SPDX-License-Identifier: GPL-3.0-only

#include "left_shift_functor.hpp"

#include "../../numerical/arithmetic.hpp"

#include <type_traits>

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T left_shift_functor::operator()(T value, T count) const noexcept
{
	// As unsigned, a negative count is past the bits of the type too.
	using count_type = typename std::make_unsigned<T>::type;
	const auto places = static_cast<count_type>(count);
	const auto bits = static_cast<count_type>(8 * sizeof(T));

	return (places < bits)
		? static_cast<T>(to_wrapping(value) << places)
		: T(0);
}

} // namespace portable
} // namespace rexlib
