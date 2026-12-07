// SPDX-License-Identifier: GPL-3.0-only

#include "slice_score_statistic.hpp"

#include <limits>

namespace rexlib
{
namespace cpu
{

template <typename T>
inline
T slice_score_statistic::get_skipping_mark() noexcept
{
	return -std::numeric_limits<T>::infinity();
}

} // namespace cpu
} // namespace rexlib
