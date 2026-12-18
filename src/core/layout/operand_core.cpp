// SPDX-License-Identifier: GPL-3.0-only

#include "operand_core.hpp"

#include <rexlib/core/layout/strided_layout.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <stdexcept>

namespace rexlib
{

operand_core::operand_core() noexcept
	: m_rank(0)
	, m_extents{}
	, m_strides{}
{
}

operand_core::operand_core(
	std::size_t rank,
	std::array<std::size_t, 3> extents,
	std::array<std::ptrdiff_t, 3> strides
) noexcept
	: m_rank(rank)
	, m_extents(extents)
	, m_strides(strides)
{
}

std::size_t operand_core::get_rank() const noexcept
{
	return m_rank;
}

std::size_t operand_core::get_extent(std::size_t axis) const noexcept
{
	return m_extents[axis];
}

std::ptrdiff_t operand_core::get_stride(std::size_t axis) const noexcept
{
	return m_strides[axis];
}

span<const std::size_t> operand_core::get_extents() const noexcept
{
	return span<const std::size_t>(m_extents.data(), m_rank);
}

span<const std::ptrdiff_t> operand_core::get_strides() const noexcept
{
	return span<const std::ptrdiff_t>(m_strides.data(), m_rank);
}

void append_operand_core(
	const operand_core &core,
	std::vector<std::vector<std::size_t>> &extents,
	std::vector<std::vector<std::ptrdiff_t>> &strides
)
{
	const auto core_extents = core.get_extents();
	const auto core_strides = core.get_strides();
	extents.emplace_back(core_extents.begin(), core_extents.end());
	strides.emplace_back(core_strides.begin(), core_strides.end());
}

operand_core make_operand_core(
	span<const std::size_t> extents,
	span<const std::ptrdiff_t> strides
) noexcept
{
	REXLIB_ASSERT( extents.size() <= 3 );
	REXLIB_ASSERT( extents.size() == strides.size() );

	std::array<std::size_t, 3> core_extents{};
	std::array<std::ptrdiff_t, 3> core_strides{};
	for (std::size_t i = 0; i < extents.size(); ++i)
	{
		core_extents[i] = extents[i];
		core_strides[i] = strides[i];
	}
	return operand_core(extents.size(), core_extents, core_strides);
}

operand_core split_trailing_core(
	const strided_layout &layout,
	std::size_t core_rank,
	std::vector<std::size_t> &batch_extents,
	std::vector<std::ptrdiff_t> &batch_strides
)
{
	std::vector<std::size_t> extents;
	std::vector<std::ptrdiff_t> strides;
	layout.get_extents(extents);
	layout.get_strides(strides);

	if (extents.size() < core_rank)
	{
		throw std::invalid_argument(
			"operand_core: operand does not have enough axes for its core."
		);
	}

	const auto batch_rank = extents.size() - core_rank;
	const auto batch_end = static_cast<std::ptrdiff_t>(batch_rank);
	batch_extents.assign(extents.begin(), extents.begin() + batch_end);
	batch_strides.assign(strides.begin(), strides.begin() + batch_end);

	std::array<std::size_t, 3> core_extents{};
	std::array<std::ptrdiff_t, 3> core_strides{};
	for (std::size_t i = 0; i < core_rank; ++i)
	{
		core_extents[i] = extents[batch_rank + i];
		core_strides[i] = strides[batch_rank + i];
	}
	return operand_core(core_rank, core_extents, core_strides);
}

operand_core pad_as_column(const operand_core &vector_core) noexcept
{
	return operand_core(
		2,
		{{ vector_core.get_extent(0), 1 }},
		{{ vector_core.get_stride(0), 1 }}
	);
}

operand_core pad_as_row(const operand_core &vector_core) noexcept
{
	return operand_core(
		2,
		{{ 1, vector_core.get_extent(0) }},
		{{ 1, vector_core.get_stride(0) }}
	);
}

} // namespace rexlib
