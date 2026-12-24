// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/alignment/match_slices_likelihood_operation.hpp>

namespace rexlib
{
namespace em
{

match_slices_likelihood_operation::match_slices_likelihood_operation(
	const gridding_window &window,
	weight_precision precision
) noexcept
	: m_window(window)
	, m_weight_precision(precision)
{
}

const gridding_window&
match_slices_likelihood_operation::get_window() const noexcept
{
	return m_window;
}

weight_precision
match_slices_likelihood_operation::get_weight_precision() const noexcept
{
	return m_weight_precision;
}

} // namespace em
} // namespace rexlib
