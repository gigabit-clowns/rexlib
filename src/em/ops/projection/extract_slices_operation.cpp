// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/em/ops/projection/extract_slices_operation.hpp>

namespace rexlib
{
namespace em
{

extract_slices_operation::extract_slices_operation(
	std::size_t extent,
	const gridding_window &window
)
	: parametric_operation(extent)
	, m_window(window)
{
}

const gridding_window& extract_slices_operation::get_window() const noexcept
{
	return m_window;
}

} // namespace em
} // namespace rexlib
