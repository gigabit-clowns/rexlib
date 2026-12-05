// SPDX-License-Identifier: GPL-3.0-only

#include "summed_slice.hpp"

#include <algorithm>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
summed_slice<T>::summed_slice(std::size_t extent)
	: m_extent(extent)
	, m_numerator(extent * (extent / 2 + 1))
	, m_denominator(extent * (extent / 2 + 1))
	, m_shells(extent / 2 + 1)
	, m_last_shell(-1)
{
}

template <typename T>
inline
void summed_slice<T>::clear() noexcept
{
	std::fill(m_numerator.begin(), m_numerator.end(), complex_type());
	std::fill(m_denominator.begin(), m_denominator.end(), T(0));
	std::fill(m_shells.begin(), m_shells.end(), T(0));
	m_last_shell = -1;
}

template <typename T>
inline
void summed_slice<T>::add_shells(
	const T *radial,
	std::ptrdiff_t radial_stride
) noexcept
{
	const auto count = static_cast<std::ptrdiff_t>(m_shells.size());
	for (std::ptrdiff_t shell = 0; shell < count; ++shell)
	{
		if (radial[shell * radial_stride] != T(0))
		{
			m_shells[static_cast<std::size_t>(shell)] = T(1);
			m_last_shell = std::max(m_last_shell, shell);
		}
	}
}

template <typename T>
inline
std::size_t summed_slice<T>::get_extent() const noexcept
{
	return m_extent;
}

template <typename T>
inline
typename summed_slice<T>::complex_type*
summed_slice<T>::get_numerator() noexcept
{
	return m_numerator.data();
}

template <typename T>
inline
const typename summed_slice<T>::complex_type*
summed_slice<T>::get_numerator() const noexcept
{
	return m_numerator.data();
}

template <typename T>
inline
T* summed_slice<T>::get_denominator() noexcept
{
	return m_denominator.data();
}

template <typename T>
inline
const T* summed_slice<T>::get_denominator() const noexcept
{
	return m_denominator.data();
}

template <typename T>
inline
const T* summed_slice<T>::get_shells() const noexcept
{
	return m_shells.data();
}

template <typename T>
inline
std::ptrdiff_t summed_slice<T>::get_last_shell() const noexcept
{
	return m_last_shell;
}

} // namespace cpu
} // namespace rexlib
