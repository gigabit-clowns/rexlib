// SPDX-License-Identifier: GPL-3.0-only

#include "value_sort_entry.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
value_sort_entry<T>::value_sort_entry() noexcept
	: m_value()
{
}

template <typename T>
inline
value_sort_entry<T>::value_sort_entry(
	const T &value,
	std::size_t /*position*/
) noexcept
	: m_value(value)
{
}

template <typename T>
inline
const T& value_sort_entry<T>::get_value() const noexcept
{
	return m_value;
}

template <typename T>
inline
typename value_sort_entry<T>::result_type
value_sort_entry<T>::get_result() const noexcept
{
	return m_value;
}

} // namespace cpu
} // namespace rexlib
