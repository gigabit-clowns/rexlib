// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/ops/parameters/axis_element_count.hpp>

#include <utility>

namespace rexlib
{
namespace ops
{

axis_element_count::axis_element_count(
	axis_list axes,
	std::size_t count
) noexcept
	: m_axes(std::move(axes))
	, m_count(count)
{
}

span<const std::size_t> axis_element_count::get_axes() const noexcept
{
	return make_span(m_axes.data(), m_axes.size());
}

std::size_t axis_element_count::get_count() const noexcept
{
	return m_count;
}

} // namespace ops
} // namespace rexlib
