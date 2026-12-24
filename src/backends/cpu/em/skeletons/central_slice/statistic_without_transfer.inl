// SPDX-License-Identifier: GPL-3.0-only

#include "statistic_without_transfer.hpp"

namespace rexlib
{
namespace cpu
{

template <typename Statistic>
template <typename T>
inline
T statistic_without_transfer<Statistic>::get_skipping_mark() noexcept
{
	return Statistic::template get_skipping_mark<T>();
}

} // namespace cpu
} // namespace rexlib
