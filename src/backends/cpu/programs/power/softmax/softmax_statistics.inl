// SPDX-License-Identifier: GPL-3.0-only

#include "softmax_statistics.hpp"

namespace rexlib
{
namespace cpu
{

inline
softmax_statistics::softmax_statistics(
	double largest,
	double divisor
) noexcept
	: m_largest(largest)
	, m_divisor(divisor)
{
}

inline
double softmax_statistics::get_largest() const noexcept
{
	return m_largest;
}

inline
double softmax_statistics::get_divisor() const noexcept
{
	return m_divisor;
}

} // namespace cpu
} // namespace rexlib
