// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/alignment/match_ctf_slices_likelihood_operation.hpp>

#include <em/ops/parameters/check_pixel_size.hpp>

namespace rexlib
{
namespace em
{

match_ctf_slices_likelihood_operation::match_ctf_slices_likelihood_operation(
	const gridding_window &window,
	const ctf_optics &optics,
	double pixel_size,
	weight_precision precision
)
	: m_window(window)
	, m_optics(optics)
	, m_pixel_size(check_pixel_size("match_ctf_slices_likelihood", pixel_size))
	, m_weight_precision(precision)
{
}

const gridding_window&
match_ctf_slices_likelihood_operation::get_window() const noexcept
{
	return m_window;
}

const ctf_optics&
match_ctf_slices_likelihood_operation::get_optics() const noexcept
{
	return m_optics;
}

double match_ctf_slices_likelihood_operation::get_pixel_size() const noexcept
{
	return m_pixel_size;
}

weight_precision
match_ctf_slices_likelihood_operation::get_weight_precision() const noexcept
{
	return m_weight_precision;
}

} // namespace em
} // namespace rexlib
