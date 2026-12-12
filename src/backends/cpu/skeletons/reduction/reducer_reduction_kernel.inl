// SPDX-License-Identifier: GPL-3.0-only

#include "reducer_reduction_kernel.hpp"

#include <rexlib/backends/portable/programs/reduction/accumulate.hpp>

#include <cstdint>

namespace rexlib
{
namespace cpu
{

template <typename Reducer>
template <typename Accumulator, typename... Ts>
inline
void reducer_reduction_kernel<Reducer>::seed(
	Accumulator &accumulator,
	const Ts *...values
) const noexcept
{
	accumulator = m_reducer.template lift<Accumulator>(load(values)...);
}

template <typename Reducer>
template <typename Accumulator, typename... Ts>
inline
void reducer_reduction_kernel<Reducer>::combine(
	Accumulator &accumulator,
	const Ts *...values
) const noexcept
{
	accumulator =
		portable::accumulate(m_reducer, accumulator, load(values)...);
}

template <typename Reducer>
template <typename Accumulator, typename T>
inline
void reducer_reduction_kernel<Reducer>::seed(
	Accumulator &accumulator,
	const T *value,
	std::size_t index
) const noexcept
{
	accumulator = m_reducer.template lift<Accumulator>(
		load(value),
		static_cast<std::int64_t>(index)
	);
}

template <typename Reducer>
template <typename Accumulator, typename T>
inline
void reducer_reduction_kernel<Reducer>::combine(
	Accumulator &accumulator,
	const T *value,
	std::size_t index
) const noexcept
{
	accumulator = portable::accumulate(
		m_reducer,
		accumulator,
		load(value),
		static_cast<std::int64_t>(index)
	);
}

template <typename Reducer>
template <typename Accumulator>
inline
void reducer_reduction_kernel<Reducer>::merge(
	Accumulator &accumulator,
	const Accumulator &other
) const noexcept
{
	accumulator = m_reducer.merge(accumulator, other);
}

template <typename Reducer>
template <typename U, typename Accumulator>
inline
void reducer_reduction_kernel<Reducer>::finalize(
	U *result,
	const Accumulator &accumulator,
	std::size_t count
) const noexcept
{
	store(result, m_reducer.finalize(accumulator, count));
}

template <typename Reducer>
template <typename Accumulator, typename R>
inline
auto reducer_reduction_kernel<Reducer>::identity(
	Accumulator &accumulator
) const noexcept
	-> decltype(
		static_cast<void>(
			std::declval<const R&>().template identity<Accumulator>()
		)
	)
{
	accumulator = m_reducer.template identity<Accumulator>();
}

} // namespace cpu
} // namespace rexlib
