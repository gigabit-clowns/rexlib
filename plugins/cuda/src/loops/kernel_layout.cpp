// SPDX-License-Identifier: GPL-3.0-only

#include "kernel_layout.hpp"

#include <rexlib/core/layout/joint_layout.hpp>

#include <algorithm>
#include <stdexcept>

namespace rexlib
{
namespace cuda
{

kernel_layout::kernel_layout(
	const joint_layout &layout,
	span<const std::size_t> element_sizes
)
	: m_number_of_operands(layout.get_number_of_operands())
	, m_kernel_rank(std::min(layout.get_rank(), flat_layout<1>::max_rank))
	, m_launch_count(0)
{
	if (element_sizes.size() != m_number_of_operands)
	{
		throw std::invalid_argument(
			"kernel_layout: One element size per operand is required."
		);
	}

	const auto extents = layout.get_extents();
	m_extents.assign(extents.begin(), extents.end());

	m_offsets.reserve(m_number_of_operands);
	m_strides.reserve(m_number_of_operands * m_extents.size());
	for (std::size_t operand = 0; operand < m_number_of_operands; ++operand)
	{
		const auto size = static_cast<std::int64_t>(element_sizes[operand]);
		m_offsets.push_back(layout.get_offset(operand) * size);
		for (const auto stride : layout.get_strides(operand))
		{
			m_strides.push_back(stride * size);
		}
	}

	if (layout.compute_element_count() != 0)
	{
		m_launch_count = 1;
		for (std::size_t axis = m_kernel_rank; axis < m_extents.size(); ++axis)
		{
			m_launch_count *= m_extents[axis];
		}
	}
}

std::size_t kernel_layout::get_number_of_operands() const noexcept
{
	return m_number_of_operands;
}

std::size_t kernel_layout::get_rank() const noexcept
{
	return m_extents.size();
}

std::size_t kernel_layout::get_kernel_rank() const noexcept
{
	return m_kernel_rank;
}

std::uint64_t kernel_layout::get_kernel_element_count() const noexcept
{
	std::uint64_t count = 1;
	for (std::size_t axis = 0; axis < m_kernel_rank; ++axis)
	{
		count *= m_extents[axis];
	}

	return count;
}

std::uint64_t kernel_layout::get_element_count() const noexcept
{
	std::uint64_t count = 1;
	for (const auto extent : m_extents)
	{
		count *= extent;
	}

	return count;
}

bool kernel_layout::is_dense(
	std::size_t operand,
	std::size_t element_size
) const noexcept
{
	if (get_element_count() <= 1)
	{
		return true;
	}

	return m_extents.size() == 1 &&
		get_stride(operand, 0) == static_cast<std::int64_t>(element_size);
}

kernel_layout kernel_layout::with_dense_operand(
	std::size_t operand,
	std::size_t element_size
) const
{
	kernel_layout result = *this;
	result.m_offsets[operand] = 0;

	auto stride = static_cast<std::int64_t>(element_size);
	for (std::size_t axis = 0; axis < m_extents.size(); ++axis)
	{
		result.m_strides[operand * m_extents.size() + axis] = stride;
		stride *= static_cast<std::int64_t>(m_extents[axis]);
	}

	return result;
}

std::size_t kernel_layout::get_packed_count(
	std::size_t operand
) const noexcept
{
	if (get_element_count() == 0)
	{
		return 0;
	}

	std::size_t count = 1;
	for (std::size_t axis = 0; axis < m_extents.size(); ++axis)
	{
		if (get_stride(operand, axis) != 0)
		{
			count *= m_extents[axis];
		}
	}

	return count;
}

std::int64_t kernel_layout::compute_packed_offset(
	std::size_t operand,
	std::size_t index
) const noexcept
{
	auto offset = m_offsets[operand];
	for (std::size_t axis = 0; axis < m_extents.size(); ++axis)
	{
		const auto stride = get_stride(operand, axis);
		if (stride != 0)
		{
			const auto position = index % m_extents[axis];
			index /= m_extents[axis];
			offset += static_cast<std::int64_t>(position) * stride;
		}
	}

	return offset;
}

kernel_layout kernel_layout::with_packed_operand(
	std::size_t operand,
	std::size_t element_size
) const
{
	kernel_layout result = *this;
	result.m_offsets[operand] = 0;

	auto stride = static_cast<std::int64_t>(element_size);
	for (std::size_t axis = 0; axis < m_extents.size(); ++axis)
	{
		auto &packed = result.m_strides[operand * m_extents.size() + axis];
		if (packed != 0)
		{
			packed = stride;
			stride *= static_cast<std::int64_t>(m_extents[axis]);
		}
	}

	return result;
}

std::size_t kernel_layout::get_launch_count() const noexcept
{
	return m_launch_count;
}

std::int64_t kernel_layout::compute_offset(
	std::size_t operand,
	std::size_t launch
) const noexcept
{
	// The launches walk the outer axes innermost first.
	auto offset = m_offsets[operand];
	for (std::size_t axis = m_kernel_rank; axis < m_extents.size(); ++axis)
	{
		const auto position = launch % m_extents[axis];
		launch /= m_extents[axis];
		offset += static_cast<std::int64_t>(position) *
			get_stride(operand, axis);
	}

	return offset;
}

std::int64_t kernel_layout::get_stride(
	std::size_t operand,
	std::size_t axis
) const noexcept
{
	return m_strides[operand * m_extents.size() + axis];
}

} // namespace cuda
} // namespace rexlib
