// SPDX-License-Identifier: GPL-3.0-only

#include <rexlib/core/dispatch/roll_layout_plan.hpp>

#include <rexlib/core/dispatch/operand_descriptor.hpp>
#include <rexlib/core/layout/joint_layout_builder.hpp>
#include <rexlib/core/layout/strided_layout.hpp>

#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rexlib
{

namespace
{

/**
 * @brief Reduce each shift modulo the extent of its axis and drop those
 * that leave their axis as it is.
 */
std::vector<roll_axis_shift> reduce_shifts(
	span<const roll_axis_shift> shifts,
	const std::vector<std::size_t> &extents
)
{
	std::vector<bool> seen(extents.size(), false);
	std::vector<roll_axis_shift> result;
	result.reserve(shifts.size());
	for (const auto &shift : shifts)
	{
		const auto axis = shift.get_axis();
		if (axis >= extents.size())
		{
			std::ostringstream message;
			message << "roll_layout_plan: axis " << axis
				<< " is out of range for an array of rank "
				<< extents.size() << ".";
			throw std::out_of_range(message.str());
		}
		if (seen[axis])
		{
			std::ostringstream message;
			message << "roll_layout_plan: axis " << axis
				<< " is shifted twice.";
			throw std::invalid_argument(message.str());
		}
		seen[axis] = true;

		const auto extent = extents[axis];
		if (extent == 0)
		{
			continue;
		}
		const auto distance = shift.get_shift() % extent;
		if (distance != 0)
		{
			result.emplace_back(axis, distance);
		}
	}
	return result;
}

std::vector<joint_layout> build_blocks(
	const std::vector<std::size_t> &extents,
	const std::vector<std::ptrdiff_t> &output_strides,
	std::ptrdiff_t output_offset,
	const std::vector<std::ptrdiff_t> &input_strides,
	std::ptrdiff_t input_offset,
	const std::vector<roll_axis_shift> &shifts
)
{
	const auto num_shifted = shifts.size();
	const std::size_t num_blocks = std::size_t(1) << num_shifted;

	std::vector<std::size_t> block_extents(extents);
	std::vector<joint_layout> blocks;
	blocks.reserve(num_blocks);

	for (std::size_t combo = 0; combo < num_blocks; ++combo)
	{
		std::ptrdiff_t out_extra_offset = 0;
		std::ptrdiff_t in_extra_offset = 0;

		for (std::size_t i = 0; i < num_shifted; ++i)
		{
			const auto &s = shifts[i];
			const auto axis = s.get_axis();
			const auto shift = s.get_shift();
			const auto extent = extents[axis];

			// Bit i chosen: the output's head reads from the input's tail
			// (the part that wraps around). Otherwise, the output's tail
			// reads from the input's head (the part that does not move).
			if ((combo >> i) & std::size_t(1))
			{
				block_extents[axis] = shift;
				in_extra_offset +=
					static_cast<std::ptrdiff_t>(extent - shift) *
					input_strides[axis];
			}
			else
			{
				block_extents[axis] = extent - shift;
				out_extra_offset +=
					static_cast<std::ptrdiff_t>(shift) *
					output_strides[axis];
			}
		}

		const auto block_extents_span = make_span(block_extents);

		joint_layout_builder builder;
		builder.add_operand(
			block_extents_span,
			make_span(output_strides),
			output_offset + out_extra_offset
		);
		builder.add_operand(
			block_extents_span,
			make_span(input_strides),
			input_offset + in_extra_offset
		);
		blocks.push_back(builder.build());
	}

	return blocks;
}

} // anonymous namespace

roll_layout_plan::roll_layout_plan(
	const operand_descriptor &output_descriptor,
	const operand_descriptor &input_descriptor,
	span<const roll_axis_shift> shifts
)
{
	const auto &output_layout = output_descriptor.get_layout();
	const auto &input_layout = input_descriptor.get_layout();

	std::vector<std::size_t> extents;
	output_layout.get_extents(extents);
	std::vector<std::size_t> input_extents;
	input_layout.get_extents(input_extents);
	if (input_extents != extents)
	{
		throw std::invalid_argument(
			"roll_layout_plan: the input does not have the extents of the "
			"output."
		);
	}

	std::vector<std::ptrdiff_t> output_strides;
	output_layout.get_strides(output_strides);
	std::vector<std::ptrdiff_t> input_strides;
	input_layout.get_strides(input_strides);

	m_blocks = build_blocks(
		extents,
		output_strides,
		output_layout.get_offset(),
		input_strides,
		input_layout.get_offset(),
		reduce_shifts(shifts, extents)
	);
}

span<const joint_layout> roll_layout_plan::get_blocks() const noexcept
{
	return make_span(m_blocks);
}

std::vector<joint_layout> roll_layout_plan::release_blocks() noexcept
{
	return std::move(m_blocks);
}

} // namespace rexlib
