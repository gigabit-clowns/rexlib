// SPDX-License-Identifier: GPL-3.0-only

#include "accumulate.hpp"

namespace rexlib
{
namespace portable
{

template <typename A, typename Reducer, typename... Values>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<has_accumulate<Reducer, A, Values...>::value, A>::type
accumulate(
	const Reducer &reducer,
	const A &accumulator,
	const Values &...values
) noexcept
{
	return reducer.accumulate(accumulator, values...);
}

template <typename A, typename Reducer, typename... Values>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!has_accumulate<Reducer, A, Values...>::value, A>::type
accumulate(
	const Reducer &reducer,
	const A &accumulator,
	const Values &...values
) noexcept
{
	return reducer.merge(
		accumulator,
		reducer.template lift<A>(values...)
	);
}

} // namespace portable
} // namespace rexlib
