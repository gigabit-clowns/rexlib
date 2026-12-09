// SPDX-License-Identifier: GPL-3.0-only

#include "sum_fold.hpp"

#include <rexlib/backends/portable/numerical/arithmetic.hpp>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
T sum_fold::operator()(const T &accumulator, const T &value) const noexcept
{
	return portable::sum_of(accumulator, value);
}

template <typename T>
inline
T sum_fold::identity() noexcept
{
	return T(0);
}

} // namespace cpu
} // namespace rexlib
