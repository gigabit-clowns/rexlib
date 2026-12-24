// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/alignment/correlate_weighted_slices_operation.hpp>

namespace rexlib
{
namespace em
{

correlate_weighted_slices_operation::correlate_weighted_slices_operation(
	const gridding_window &window,
	weight_precision precision
) noexcept
	: m_window(window)
	, m_weight_precision(precision)
{
}

const gridding_window&
correlate_weighted_slices_operation::get_window() const noexcept
{
	return m_window;
}

weight_precision
correlate_weighted_slices_operation::get_weight_precision() const noexcept
{
	return m_weight_precision;
}

} // namespace em
} // namespace rexlib
