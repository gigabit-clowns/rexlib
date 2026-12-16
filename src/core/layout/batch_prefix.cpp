// SPDX-License-Identifier: GPL-3.0-only

#include "batch_prefix.hpp"

#include <core/layout/axis_values.hpp>

#include <rexlib/core/platform/assert.hpp>

#include <utility>

namespace rexlib
{

batch_prefix::batch_prefix(
	const operand_core &core,
	std::vector<std::size_t> extents,
	std::vector<std::ptrdiff_t> strides,
	std::ptrdiff_t offset
)
	: m_core(core)
	, m_extents(std::move(extents))
	, m_strides(std::move(strides))
	, m_offset(offset)
{
	REXLIB_ASSERT(m_extents.size() == m_strides.size());
}

const operand_core& batch_prefix::get_core() const noexcept
{
	return m_core;
}

std::ptrdiff_t batch_prefix::get_offset() const noexcept
{
	return m_offset;
}

std::size_t batch_prefix::get_extent(std::size_t axis) const noexcept
{
	return m_extents[axis];
}

bool batch_prefix::spans(std::size_t axis) const noexcept
{
	return m_extents[axis] > 1;
}

bool batch_prefix::steps(std::size_t axis) const noexcept
{
	return spans(axis) && m_strides[axis] != 0;
}

std::vector<std::ptrdiff_t> batch_prefix::select_strides(
	span<const std::size_t> axes
) const
{
	return select_axes(make_span(m_strides), axes);
}

} // namespace rexlib
