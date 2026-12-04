// SPDX-License-Identifier: GPL-3.0-only

#include "batch_frame.hpp"

#include <core/layout/axis_values.hpp>

#include <rexlib/core/layout/broadcast.hpp>
#include <rexlib/core/platform/assert.hpp>

#include <utility>

namespace rexlib
{
namespace cpu
{

namespace
{

/**
 * @brief Align the extents of an operand to a frame of a rank.
 */
std::vector<std::size_t> align_extents(
	const std::vector<std::size_t> &extents,
	std::size_t rank
)
{
	std::vector<std::size_t> result(rank - extents.size(), 1);
	result.insert(result.end(), extents.cbegin(), extents.cend());
	return result;
}

} // anonymous namespace

batch_frame::batch_frame(
	span<const strided_layout> layouts,
	span<const std::size_t> core_ranks
)
{
	REXLIB_ASSERT(layouts.size() == core_ranks.size());

	std::vector<operand_core> cores;
	std::vector<strided_layout> prefixes;
	std::vector<std::vector<std::size_t>> prefix_extents;
	cores.reserve(layouts.size());
	prefixes.reserve(layouts.size());
	prefix_extents.reserve(layouts.size());
	for (std::size_t i = 0; i < layouts.size(); ++i)
	{
		std::vector<std::size_t> extents;
		std::vector<std::ptrdiff_t> strides;
		cores.push_back(
			split_trailing_core(layouts[i], core_ranks[i], extents, strides)
		);
		prefixes.push_back(
			strided_layout::make_custom_layout(
				make_span(extents),
				make_span(strides),
				layouts[i].get_offset()
			)
		);
		broadcast_extents_accumulate(m_extents, make_span(extents));
		prefix_extents.push_back(std::move(extents));
	}

	m_operands.reserve(layouts.size());
	for (std::size_t i = 0; i < layouts.size(); ++i)
	{
		const auto aligned = prefixes[i].broadcast_to(make_span(m_extents));
		std::vector<std::ptrdiff_t> strides;
		aligned.get_strides(strides);
		m_operands.emplace_back(
			cores[i],
			align_extents(prefix_extents[i], m_extents.size()),
			std::move(strides),
			aligned.get_offset()
		);
	}
}

std::size_t batch_frame::get_rank() const noexcept
{
	return m_extents.size();
}

std::size_t batch_frame::get_extent(std::size_t axis) const noexcept
{
	return m_extents[axis];
}

std::size_t batch_frame::get_operand_count() const noexcept
{
	return m_operands.size();
}

const batch_prefix& batch_frame::get_operand(
	std::size_t operand
) const noexcept
{
	return m_operands[operand];
}

std::vector<std::size_t> batch_frame::select_extents(
	span<const std::size_t> axes
) const
{
	return select_axes(make_span(m_extents), axes);
}

void batch_frame::add_operand(
	joint_layout_builder &builder,
	std::size_t operand,
	span<const std::size_t> axes
) const
{
	const auto extents = select_extents(axes);
	const auto strides = m_operands[operand].select_strides(axes);
	builder.add_operand(
		make_span(extents),
		make_span(strides),
		m_operands[operand].get_offset()
	);
}

void batch_frame::add_displacement(
	joint_layout_builder &builder,
	std::size_t operand,
	span<const std::size_t> axes
) const
{
	const auto extents = select_extents(axes);
	const auto strides = m_operands[operand].select_strides(axes);
	builder.add_operand(make_span(extents), make_span(strides), 0);
}

} // namespace cpu
} // namespace rexlib
