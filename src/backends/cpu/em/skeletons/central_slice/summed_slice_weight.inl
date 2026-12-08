// SPDX-License-Identifier: GPL-3.0-only

#include "summed_slice_weight.hpp"

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
summed_slice_weight::slice_state<T>::slice_state() noexcept
	: m_denominator(nullptr)
	, m_row_stride(0)
{
}

template <typename T>
inline
summed_slice_weight::slice_state<T>::slice_state(
	const summed_slice<T> &sum
) noexcept
	: m_denominator(sum.get_denominator())
	, m_row_stride(static_cast<std::ptrdiff_t>(sum.get_extent() / 2 + 1))
{
}

template <typename T>
inline
T summed_slice_weight::slice_state<T>::get_weight(
	std::ptrdiff_t stored_row,
	std::ptrdiff_t column
) const noexcept
{
	return m_denominator[stored_row * m_row_stride + column];
}

template <typename T>
inline
void summed_slice_weight::fill(
	const slice_state<T> &state,
	std::ptrdiff_t stored_row,
	double,
	std::ptrdiff_t k_begin,
	std::size_t count,
	T *numerator_weights,
	T *denominator_weights
) noexcept
{
	for (std::size_t i = 0; i < count; ++i)
	{
		numerator_weights[i] = T(1);
		denominator_weights[i] = state.get_weight(
			stored_row,
			k_begin + static_cast<std::ptrdiff_t>(i)
		);
	}
}

} // namespace cpu
} // namespace rexlib
