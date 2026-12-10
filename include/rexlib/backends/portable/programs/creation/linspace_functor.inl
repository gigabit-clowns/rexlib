// SPDX-License-Identifier: GPL-3.0-only

#include "linspace_functor.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
linspace_functor<T>::linspace_functor(
	T start,
	T stop,
	std::size_t count,
	bool endpoint
) noexcept
	: m_start(start)
	, m_step((stop - start) / to_element(interval_count(count, endpoint)))
	, m_stop(stop)
	// Out of range when no sample is pinned to the stop, so that the
	// single sample of a segment with one keeps its start.
	, m_stop_index((endpoint && count > 1) ? count - 1 : count)
{
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T linspace_functor<T>::operator()(std::size_t index) const noexcept
{
	// The near end is exact already, the spacing being multiplied by
	// zero there.
	return (index == m_stop_index)
		? m_stop
		: m_start + to_element(index) * m_step;
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
std::size_t linspace_functor<T>::interval_count(
	std::size_t count,
	bool endpoint
) noexcept
{
	const std::size_t inclusive = count > 1 ? count - 1 : 1;
	const std::size_t exclusive = count > 0 ? count : 1;
	return endpoint ? inclusive : exclusive;
}

template <typename T>
template <typename U>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<!is_complex_value<U>::value, U>::type
linspace_functor<T>::to_element(std::size_t count) noexcept
{
	return static_cast<U>(count);
}

template <typename T>
template <typename U>
REXLIB_PORTABLE_FUNCTION inline
typename std::enable_if<is_complex_value<U>::value, U>::type
linspace_functor<T>::to_element(std::size_t count) noexcept
{
	using part_type = typename U::value_type;
	return U(static_cast<part_type>(count), part_type(0));
}

} // namespace portable
} // namespace rexlib
