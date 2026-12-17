// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/alignment/correlate_ctf_slices_operation.hpp>

#include <em/ops/parameters/check_pixel_size.hpp>

namespace rexlib
{
namespace em
{

correlate_ctf_slices_operation::correlate_ctf_slices_operation(
	const gridding_window &window,
	const ctf_optics &optics,
	double pixel_size,
	weight_precision precision
)
	: m_window(window)
	, m_optics(optics)
	, m_pixel_size(check_pixel_size("correlate_ctf_slices", pixel_size))
	, m_weight_precision(precision)
{
}

const gridding_window&
correlate_ctf_slices_operation::get_window() const noexcept
{
	return m_window;
}

const ctf_optics&
correlate_ctf_slices_operation::get_optics() const noexcept
{
	return m_optics;
}

double correlate_ctf_slices_operation::get_pixel_size() const noexcept
{
	return m_pixel_size;
}

weight_precision
correlate_ctf_slices_operation::get_weight_precision() const noexcept
{
	return m_weight_precision;
}

} // namespace em
} // namespace rexlib
