// SPDX-License-Identifier: GPL-3.0-only

#include "position_sort_entry.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
position_sort_entry<T>::position_sort_entry() noexcept
	: m_value()
	, m_position(0)
{
}

template <typename T>
inline
position_sort_entry<T>::position_sort_entry(
	const T &value,
	std::size_t position
) noexcept
	: m_value(value)
	, m_position(static_cast<std::int64_t>(position))
{
}

template <typename T>
inline
const T& position_sort_entry<T>::get_value() const noexcept
{
	return m_value;
}

template <typename T>
inline
typename position_sort_entry<T>::result_type
position_sort_entry<T>::get_result() const noexcept
{
	return m_position;
}

} // namespace cpu
} // namespace rexlib
