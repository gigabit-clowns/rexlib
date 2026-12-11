// SPDX-License-Identifier: GPL-3.0-only

#include "all_reducer.hpp"

#include "../../numerical/boolean_cast.hpp"

namespace rexlib
{
namespace portable
{

template <typename A, typename T>
REXLIB_PORTABLE_FUNCTION inline
A all_reducer::lift(T value) const noexcept
{
	return boolean_cast(value);
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A all_reducer::merge(A accumulator, A other) const noexcept
{
	return accumulator && other;
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A all_reducer::finalize(A accumulator, std::size_t /*count*/) const noexcept
{
	return accumulator;
}

template <typename A>
REXLIB_PORTABLE_FUNCTION inline
A all_reducer::identity() const noexcept
{
	return A(true);
}

} // namespace portable
} // namespace rexlib
