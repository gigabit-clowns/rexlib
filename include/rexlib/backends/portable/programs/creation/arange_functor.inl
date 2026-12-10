// SPDX-License-Identifier: GPL-3.0-only

#include "arange_functor.hpp"

#include "../../numerical/arithmetic.hpp"

namespace rexlib
{
namespace portable
{

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
arange_functor<T>::arange_functor(T start, T step) noexcept
	: m_start(start)
	, m_step(step)
{
}

template <typename T>
REXLIB_PORTABLE_FUNCTION inline
T arange_functor<T>::operator()(std::size_t index) const noexcept
{
	return sum_of(m_start, product_of(static_cast<T>(index), m_step));
}

} // namespace portable
} // namespace rexlib
